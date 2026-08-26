<?php

declare(strict_types=1);

namespace echidna\protocol;

use echidna\enum\PacketType;

final class ViolationFlagPacket extends DataPacket {
    public const NETWORK_ID = PacketType::VIOLATION_FLAG;

    public string $flagCode = "";
    public string $details = "";
    public string $player = "";
    public int $processId = 0;
    public int $timestamp = 0;
    public string $extraData = "";
    public int $fileSize = 0;

    public static function create(
        string $flagCode,
        string $details,
        string $player,
        int $processId,
        int $timestamp,
        string $extraData = "",
        int $fileSize = 0
    ): self {
        $pk = new self();
        $pk->flagCode = $flagCode;
        $pk->details = $details;
        $pk->player = $player;
        $pk->processId = $processId;
        $pk->timestamp = $timestamp;
        $pk->extraData = $extraData;
        $pk->fileSize = $fileSize;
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
                    $this->flagCode = $in->getString();
                    break;
                case 2:
                    $this->details = $in->getString();
                    break;
                case 3:
                    $this->player = $in->getString();
                    break;
                case 4:
                    $this->processId = $in->getUInt32();
                    break;
                case 5:
                    $this->timestamp = $in->getUInt64();
                    break;
                case 6:
                    $this->extraData = $in->getString();
                    break;
                case 7:
                    $this->fileSize = $in->getUInt64();
                    break;
                default:
                    $in->skipField($wireType);
                    break;
            }
        }
    }

    protected function encodePayload(Marshall $out): void {
        if ($this->flagCode !== "") {
            $out->putString(1, $this->flagCode);
        }
        if ($this->details !== "") {
            $out->putString(2, $this->details);
        }
        if ($this->player !== "") {
            $out->putString(3, $this->player);
        }
        if ($this->processId !== 0) {
            $out->putUInt32(4, $this->processId);
        }
        if ($this->timestamp !== 0) {
            $out->putUInt64(5, $this->timestamp);
        }
        if ($this->extraData !== "") {
            $out->putString(6, $this->extraData);
        }
        if ($this->fileSize !== 0) {
            $out->putUInt64(7, $this->fileSize);
        }
    }

    public function handle(PacketHandlerInterface $handler): bool {
        return $handler->handleViolationFlag($this);
    }
}
