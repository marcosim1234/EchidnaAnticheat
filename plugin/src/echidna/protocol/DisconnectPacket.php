<?php

declare(strict_types=1);

namespace echidna\protocol;

use echidna\enum\DisconnectReason;
use echidna\enum\PacketType;

final class DisconnectPacket extends DataPacket {
    public const NETWORK_ID = PacketType::DISCONNECT;

    public int $reason = DisconnectReason::UNKNOWN;
    public string $player = "";
    public int $timestamp = 0;

    public static function create(
        int $reason,
        string $player,
        int $timestamp
    ): self {
        $pk = new self();
        $pk->reason = $reason;
        $pk->player = $player;
        $pk->timestamp = $timestamp;
        return $pk;
    }

    protected function decodePayload(Marshall $in): void {
        $fieldNumber = 0;
        $wireType = 0;

        while ($in->hasMore()) {
            if (!$in->getTag($fieldNumber, $wireType)) {
                break;
            }

            switch ($fieldNumber) {
                case 1:
                    $this->reason = $in->getUInt32();
                    break;
                case 2:
                    $this->player = $in->getString();
                    break;
                case 3:
                    $this->timestamp = $in->getUInt64();
                    break;
                default:
                    $in->skipField($wireType);
                    break;
            }
        }
    }

    protected function encodePayload(Marshall $out): void {
        if ($this->reason !== DisconnectReason::UNKNOWN) {
            $out->putUInt32(1, $this->reason);
        }
        if ($this->player !== "") {
            $out->putString(2, $this->player);
        }
        if ($this->timestamp !== 0) {
            $out->putUInt64(3, $this->timestamp);
        }
    }

    public function handle(PacketHandlerInterface $handler): bool {
        return $handler->handleDisconnect($this);
    }
}
