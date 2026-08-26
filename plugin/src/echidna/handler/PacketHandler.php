<?php

declare(strict_types=1);

namespace echidna\handler;

use echidna\protocol\ClientCreationPacket;
use echidna\protocol\ClientXboxSwitchPacket;
use echidna\protocol\DisconnectPacket;
use echidna\protocol\HeartbeatPacket;
use echidna\protocol\PacketHandlerInterface;
use echidna\protocol\ViolationFlagPacket;

abstract class PacketHandler implements PacketHandlerInterface {
    public function handleClientCreation(ClientCreationPacket $packet): bool {
        return false;
    }

    public function handleViolationFlag(ViolationFlagPacket $packet): bool {
        return false;
    }

    public function handleClientXboxSwitch(ClientXboxSwitchPacket $packet): bool {
        return false;
    }

    public function handleDisconnect(DisconnectPacket $packet): bool {
        return false;
    }

    public function handleHeartbeat(HeartbeatPacket $packet): bool {
        return false;
    }
}
