<?php

declare(strict_types=1);

namespace echidna\event;

use echidna\network\SocketAddress;
use echidna\protocol\DataPacket;
use echidna\session\EchidnaSession;
use pocketmine\event\Cancellable;
use pocketmine\event\CancellableTrait;
use pocketmine\event\Event;

class EchidnaPacketSendEvent extends Event implements Cancellable {
    use CancellableTrait;

    public function __construct(
        private DataPacket $packet,
        private SocketAddress $address,
        private ?EchidnaSession $session = null
    ) {}

    public function getPacket(): DataPacket {
        return $this->packet;
    }

    public function setPacket(DataPacket $packet): void {
        $this->packet = $packet;
    }

    public function getAddress(): SocketAddress {
        return $this->address;
    }

    public function getSession(): ?EchidnaSession {
        return $this->session;
    }
}
