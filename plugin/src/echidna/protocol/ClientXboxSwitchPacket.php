<?php

declare(strict_types=1);

namespace echidna\protocol;

use echidna\enum\PacketType;

final class ClientXboxSwitchPacket extends DataPacket {
    public const NETWORK_ID = PacketType::CLIENT_XBOX_SWITCH;

    public string $oldPlayer = "";
    public string $newPlayer = "";
    public int $timestamp = 0;

    public static function create(
        string $oldPlayer,
        string $newPlayer,
        int $timestamp
    ): self {
        $pk = new self();
        $pk->oldPlayer = $oldPlayer;
        $pk->newPlayer = $newPlayer;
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
                    $this->oldPlayer = $in->getString();
                    break;
                case 2:
                    $this->newPlayer = $in->getString();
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
        if ($this->oldPlayer !== "") {
            $out->putString(1, $this->oldPlayer);
        }
        if ($this->newPlayer !== "") {
            $out->putString(2, $this->newPlayer);
        }
        if ($this->timestamp !== 0) {
            $out->putUInt64(3, $this->timestamp);
        }
    }

    public function handle(PacketHandlerInterface $handler): bool {
        return $handler->handleClientXboxSwitch($this);
    }
}
