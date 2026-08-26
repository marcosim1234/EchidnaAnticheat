<?php

declare(strict_types=1);

namespace echidna\session;

use echidna\enum\DisconnectReason;
use echidna\handler\PacketHandler;
use echidna\network\EchidnaNetworkInterface;
use echidna\network\SocketAddress;
use echidna\protocol\DataPacket;
use echidna\protocol\DisconnectPacket;
use echidna\protocol\ViolationFlagPacket;

final class EchidnaSession {
    /** @var ViolationFlagPacket[] */
    private array $violations = [];
    private float $lastHeartbeatTime;
    private int $lastHeartbeatTick = 0;
    private ?PacketHandler $packetHandler = null;

    public function __construct(
        private EchidnaNetworkInterface $interface,
        private SocketAddress $address,
        private string $player,
        private string $clientVersion,
        private string $osInfo,
        private int $minecraftPid,
        private int $sessionStartTimestamp,
        private string $hardwareId
    ) {
        $this->lastHeartbeatTime = microtime(true);
    }

    public function getPacketHandler(): ?PacketHandler {
        return $this->packetHandler;
    }

    public function setPacketHandler(PacketHandler $handler): void {
        $this->packetHandler = $handler;
    }

    public function handleDataPacket(DataPacket $packet): bool {
        return $this->packetHandler !== null && $packet->handle($this->packetHandler);
    }

    public function getAddress(): SocketAddress {
        return $this->address;
    }

    public function setAddress(SocketAddress $address): void {
        $this->address = $address;
    }

    public function getPlayer(): string {
        return $this->player;
    }

    public function setPlayer(string $player): void {
        $this->player = $player;
    }

    public function getClientVersion(): string {
        return $this->clientVersion;
    }

    public function getOsInfo(): string {
        return $this->osInfo;
    }

    public function getMinecraftPid(): int {
        return $this->minecraftPid;
    }

    public function getSessionStartTimestamp(): int {
        return $this->sessionStartTimestamp;
    }

    public function getHardwareId(): string {
        return $this->hardwareId;
    }

    public function getLastHeartbeatTime(): float {
        return $this->lastHeartbeatTime;
    }

    public function updateHeartbeat(int $tick = 0): void {
        $this->lastHeartbeatTime = microtime(true);
        $this->lastHeartbeatTick = $tick;
    }

    public function getLastHeartbeatTick(): int {
        return $this->lastHeartbeatTick;
    }

    public function isAlive(float $timeoutSeconds = 15.0): bool {
        return (microtime(true) - $this->lastHeartbeatTime) <= $timeoutSeconds;
    }

    public function addViolation(ViolationFlagPacket $violation): void {
        $this->violations[] = $violation;
    }

    /**
     * @return ViolationFlagPacket[]
     */
    public function getViolations(): array {
        return $this->violations;
    }

    public function getViolationCount(): int {
        return count($this->violations);
    }

    public function sendPacket(DataPacket $packet): void {
        $this->interface->sendPacket($packet, $this->address);
    }

    public function terminateProcess(): void {
        $this->sendPacket(DisconnectPacket::create(
            DisconnectReason::SERVER_TERMINATE,
            $this->player,
            (int) (microtime(true) * 1000)
        ));
    }

    public function disconnect(int $reason = DisconnectReason::CLIENT_STOP): void {
        $this->sendPacket(DisconnectPacket::create(
            $reason,
            $this->player,
            (int) (microtime(true) * 1000)
        ));
    }
}
