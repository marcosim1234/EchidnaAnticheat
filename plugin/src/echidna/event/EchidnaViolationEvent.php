<?php

declare(strict_types=1);

namespace echidna\event;

use echidna\protocol\ViolationFlagPacket;
use echidna\session\EchidnaSession;
use pocketmine\event\Cancellable;
use pocketmine\event\CancellableTrait;
use pocketmine\event\Event;

class EchidnaViolationEvent extends Event implements Cancellable {
    use CancellableTrait;

    public function __construct(
        private EchidnaSession $session,
        private ViolationFlagPacket $violation
    ) {}

    public function getSession(): EchidnaSession {
        return $this->session;
    }

    public function getViolation(): ViolationFlagPacket {
        return $this->violation;
    }
}
