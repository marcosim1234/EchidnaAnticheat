<?php

declare(strict_types=1);

namespace echidna\session;

use echidna\EchidnaPlugin;
use echidna\handler\EchidnaSessionPacketHandler;
use echidna\network\EchidnaNetworkInterface;
use echidna\network\SocketAddress;
use echidna\protocol\ClientCreationPacket;
use echidna\protocol\DataPacket;

class EchidnaSessionManager {
    /** @var array<string, EchidnaSession> */
    private array $sessionsByPlayer = [];

    /** @var array<string, EchidnaSession> */
    private array $sessionsByAddress = [];

    public function __construct(
        private EchidnaPlugin $plugin,
        private EchidnaNetworkInterface $interface
    ) {}

    public function getSessionByPlayer(string $player): ?EchidnaSession {
        return $this->sessionsByPlayer[strtolower($player)] ?? null;
    }

    public function getSessionByAddress(SocketAddress $address): ?EchidnaSession {
        return $this->sessionsByAddress[$address->toString()] ?? null;
    }

    /**
     * @return EchidnaSession[]
     */
    public function getAllSessions(): array {
        return array_values($this->sessionsByPlayer);
    }

    public function registerSession(EchidnaSession $session): void {
        $key = strtolower($session->getPlayer());
        $addrKey = $session->getAddress()->toString();

        $this->sessionsByPlayer[$key] = $session;
        $this->sessionsByAddress[$addrKey] = $session;
    }

    public function removeSession(EchidnaSession $session): void {
        $key = strtolower($session->getPlayer());
        $addrKey = $session->getAddress()->toString();

        unset($this->sessionsByPlayer[$key]);
        unset($this->sessionsByAddress[$addrKey]);
    }

    public function updateSessionPlayer(EchidnaSession $session, string $newPlayer): void {
        $oldKey = strtolower($session->getPlayer());
        $newKey = strtolower($newPlayer);

        unset($this->sessionsByPlayer[$oldKey]);
        $session->setPlayer($newPlayer);
        $this->sessionsByPlayer[$newKey] = $session;
    }

    public function handleIncomingPacket(DataPacket $packet, SocketAddress $address): void {
        $session = $this->getSessionByAddress($address);

        if ($session === null && $packet instanceof ClientCreationPacket) {
            $session = new EchidnaSession(
                $this->interface,
                $address,
                $packet->player,
                $packet->clientVersion,
                $packet->osInfo,
                $packet->minecraftPid,
                $packet->timestamp,
                $packet->hardwareId
            );

            $handler = new EchidnaSessionPacketHandler($this->plugin, $session);
            $session->setPacketHandler($handler);

            $this->registerSession($session);

            $session->handleDataPacket($packet);
            return;
        }

        if ($session !== null) {
            $session->handleDataPacket($packet);
        }
    }

    public function checkTimeouts(float $timeoutSeconds = 15.0): void {
        foreach ($this->sessionsByPlayer as $session) {
            if (!$session->isAlive($timeoutSeconds)) {
                $this->plugin->getLogger()->info(
                    "§c[Echidna] Session timed out for §f{$session->getPlayer()}§c (no heartbeats for {$timeoutSeconds}s)"
                );
                $this->removeSession($session);
            }
        }
    }
}
