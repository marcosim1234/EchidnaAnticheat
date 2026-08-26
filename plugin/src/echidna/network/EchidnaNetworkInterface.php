<?php

declare(strict_types=1);

namespace echidna\network;

use echidna\EchidnaPlugin;
use echidna\enum\DisconnectReason;
use echidna\event\EchidnaPacketReceiveEvent;
use echidna\event\EchidnaPacketSendEvent;
use echidna\protocol\DataPacket;
use echidna\protocol\DisconnectPacket;
use echidna\protocol\PacketPool;
use pmmp\encoding\DataDecodeException;
use pmmp\thread\ThreadSafeArray;
use pocketmine\network\NetworkInterface;
use pocketmine\snooze\SleeperHandler;
use pocketmine\snooze\SleeperHandlerEntry;
use pocketmine\thread\Thread;
use pocketmine\utils\AssumptionFailedError;

final class EchidnaNetworkInterface implements NetworkInterface {
    private EchidnaSocketThread $thread;
    private PacketPool $packetPool;

    private ThreadSafeArray $shared;

    private string $name = "EchidnaAnticheat";

    public function __construct(
        private EchidnaPlugin $plugin,
        SleeperHandler $sleeperHandler,
        private string $bindIp = "0.0.0.0",
        private int $bindPort = 19133
    ) {
        $this->packetPool = new PacketPool();
        $this->shared = new ThreadSafeArray();
        $sleeper = $sleeperHandler->addNotifier(function () {
            while(($buffer = $this->shared->shift()) !== null) {
                $this->processInbound($buffer);
            }
        });
        $this->thread = new EchidnaSocketThread($this->bindIp, $this->bindPort, $this->shared, $sleeper);
    }

    public function start(): void {
        $this->thread->start();
        $this->plugin->getLogger()->info(
            "§a[Echidna][Network] listening on: §f{$this->bindIp}:{$this->bindPort}"
        );
    }

    public function setName(string $name): void {
        $this->name = $name;
    }

    public function getName(): string {
        return $this->name;
    }

    public function shutdown(): void {
        $this->thread->quit();
    }

    public function tick(): void {
        if(!$this->thread->isRunning()){
            $this->plugin->getServer()->getpluginmanager()->disablePlugin($this->plugin);
        }
    }

    public function processInbound(string $buffer): void {
        $sessionManager = $this->plugin->getSessionManager();

        if (strlen($buffer) < 4) {
            return;
        }

        $header = unpack("vlen/nport", substr($buffer, 0, 4));
        if ($header === false) {
            return;
        }

        $ipLen = $header["len"];
        $fromPort = $header["port"];

        if (strlen($buffer) < 4 + $ipLen) {
            return;
        }

        $fromIp = substr($buffer, 4, $ipLen);
        $payload = substr($buffer, 4 + $ipLen);
        $address = new SocketAddress($fromIp, (int) $fromPort);

        try {
            $packet = $this->packetPool->getPacketFromBuffer(
                $payload,
                fn(string $msg) => $this->plugin->getLogger()->debug("[Echidna][Protocol] $msg")
            );

            if ($packet === null) {

                return;
            }

            $session = $sessionManager->getSessionByAddress($address);

            $ev = new EchidnaPacketReceiveEvent($packet, $address, $session);
            $ev->call();

            if ($ev->isCancelled()) {
                return;
            }

            $sessionManager->handleIncomingPacket($packet, $address);
        } catch (DataDecodeException $e) {
            $this->plugin->getLogger()->debug(
                "§e[Echidna][Protocol] Malformed packet from {$address->toString()}: {$e->getMessage()}"
            );

            $session = $sessionManager->getSessionByAddress($address);
            $playerName = $session !== null ? $session->getPlayer() : "";

            $disconnectPacket = DisconnectPacket::create(
                DisconnectReason::UNKNOWN,
                $playerName,
                (int) (microtime(true) * 1000)
            );
            $this->sendPacket($disconnectPacket, $address);

            if ($session !== null) {
                $sessionManager->removeSession($session);
            }
        }
    }

    public function sendPacket(DataPacket $packet, SocketAddress $address): bool {
        $session = $this->plugin->getSessionManager()->getSessionByAddress($address);

        $ev = new EchidnaPacketSendEvent($packet, $address, $session);
        $ev->call();

        if ($ev->isCancelled()) {
            return false;
        }

        $raw = $this->packetPool->encodePacket($ev->getPacket());
        $this->thread->pushOutbound($address->ip, $address->port, $raw);
        return true;
    }
}
