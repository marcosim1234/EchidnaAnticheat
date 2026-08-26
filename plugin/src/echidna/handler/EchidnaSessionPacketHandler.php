<?php

declare(strict_types=1);

namespace echidna\handler;

use echidna\EchidnaPlugin;
use echidna\event\EchidnaViolationEvent;
use echidna\protocol\ClientCreationPacket;
use echidna\protocol\ClientXboxSwitchPacket;
use echidna\protocol\DisconnectPacket;
use echidna\protocol\HeartbeatPacket;
use echidna\protocol\ViolationFlagPacket;
use echidna\session\EchidnaSession;

class EchidnaSessionPacketHandler extends PacketHandler {
    public function __construct(
        private EchidnaPlugin $plugin,
        private EchidnaSession $session
    ) {}

    public function handleClientCreation(ClientCreationPacket $packet): bool {
        $this->session->setPlayer($packet->player);
        return true;
    }

    public function handleViolationFlag(ViolationFlagPacket $packet): bool {
        $this->session->addViolation($packet);

        $ev = new EchidnaViolationEvent($this->session, $packet);
        $ev->call();

        return $ev->isCancelled();
    }

    public function handleClientXboxSwitch(ClientXboxSwitchPacket $packet): bool {
        $oldPlayer = $this->session->getPlayer();
        $this->plugin->getSessionManager()->updateSessionPlayer($this->session, $packet->newPlayer);

        $this->plugin->getLogger()->debug(
            "§6[Echidna] Xbox account switch: §f{$oldPlayer} §6-> §f{$packet->newPlayer}"
        );

        return true;
    }

    public function handleDisconnect(DisconnectPacket $packet): bool {
        $this->plugin->getSessionManager()->removeSession($this->session);

        $this->plugin->getLogger()->info(
            "§7[Echidna] Session closed for §f{$this->session->getPlayer()}§7 (Reason: {$packet->reason})"
        );

        return true;
    }

    public function handleHeartbeat(HeartbeatPacket $packet): bool {
        $this->session->updateHeartbeat($packet->tick);
        return true;
    }
}
