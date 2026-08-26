<?php

declare(strict_types=1);

namespace echidna\protocol;

use echidna\enum\PacketType;

final class HeartbeatPacket extends DataPacket {
    public const NETWORK_ID = PacketType::HEARTBEAT;

    public string $player = "";
    public int $timestamp = 0;
    public int $tick = 0;

    public static function create(
        string $player,
        int $timestamp,
        int $tick
    ): self {
        $pk = new self();
        $pk->player = $player;
        $pk->timestamp = $timestamp;
        $pk->tick = $tick;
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
                    $this->player = $in->getString();
                    break;
                case 2:
                    $this->timestamp = $in->getUInt64();
                    break;
                case 3:
                    $this->tick = $in->getUInt32();
                    break;
                default:
                    $in->skipField($wireType);
                    break;
            }
        }
    }

    protected function encodePayload(Marshall $out): void {
        if ($this->player !== "") {
            $out->putString(1, $this->player);
        }
        if ($this->timestamp !== 0) {
            $out->putUInt64(2, $this->timestamp);
        }
        if ($this->tick !== 0) {
            $out->putUInt32(3, $this->tick);
        }
    }

    public function handle(PacketHandlerInterface $handler): bool {
        return $handler->handleHeartbeat($this);
    }
}
