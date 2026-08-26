<?php

declare(strict_types=1);

namespace echidna\protocol;

use echidna\enum\PacketType;

final class ClientCreationPacket extends DataPacket {
    public const NETWORK_ID = PacketType::CLIENT_CREATION;

    public string $player = "";
    public string $clientVersion = "";
    public string $osInfo = "";
    public int $minecraftPid = 0;
    public int $timestamp = 0;
    public string $hardwareId = "";

    public static function create(
        string $player,
        string $clientVersion,
        string $osInfo,
        int $minecraftPid,
        int $timestamp,
        string $hardwareId
    ): self {
        $pk = new self();
        $pk->player = $player;
        $pk->clientVersion = $clientVersion;
        $pk->osInfo = $osInfo;
        $pk->minecraftPid = $minecraftPid;
        $pk->timestamp = $timestamp;
        $pk->hardwareId = $hardwareId;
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
                    $this->clientVersion = $in->getString();
                    break;
                case 3:
                    $this->osInfo = $in->getString();
                    break;
                case 4:
                    $this->minecraftPid = $in->getUInt32();
                    break;
                case 5:
                    $this->timestamp = $in->getUInt64();
                    break;
                case 6:
                    $this->hardwareId = $in->getString();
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
        if ($this->clientVersion !== "") {
            $out->putString(2, $this->clientVersion);
        }
        if ($this->osInfo !== "") {
            $out->putString(3, $this->osInfo);
        }
        if ($this->minecraftPid !== 0) {
            $out->putUInt32(4, $this->minecraftPid);
        }
        if ($this->timestamp !== 0) {
            $out->putUInt64(5, $this->timestamp);
        }
        if ($this->hardwareId !== "") {
            $out->putString(6, $this->hardwareId);
        }
    }

    public function handle(PacketHandlerInterface $handler): bool {
        return $handler->handleClientCreation($this);
    }
}
