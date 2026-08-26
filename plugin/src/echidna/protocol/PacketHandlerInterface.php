<?php

declare(strict_types=1);

namespace echidna\protocol;

interface PacketHandlerInterface {
    public function handleClientCreation(ClientCreationPacket $packet): bool;

    public function handleViolationFlag(ViolationFlagPacket $packet): bool;

    public function handleClientXboxSwitch(ClientXboxSwitchPacket $packet): bool;

    public function handleDisconnect(DisconnectPacket $packet): bool;

    public function handleHeartbeat(HeartbeatPacket $packet): bool;
}
