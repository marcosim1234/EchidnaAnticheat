<?php

declare(strict_types=1);

namespace echidna\protocol;

use Closure;
use echidna\enum\PacketType;
use echidna\enum\WireType;
use pmmp\encoding\DataDecodeException;

class PacketPool {
    /** @var array<int, DataPacket> */
    protected array $packetPool = [];

    public function __construct() {
        $this->registerPacket(new ClientCreationPacket());
        $this->registerPacket(new ViolationFlagPacket());
        $this->registerPacket(new ClientXboxSwitchPacket());
        $this->registerPacket(new DisconnectPacket());
        $this->registerPacket(new HeartbeatPacket());
    }

    public function registerPacket(DataPacket $packet): void {
        $this->packetPool[$packet->pid()] = clone $packet;
    }

    public function getPacketById(int $pid): ?DataPacket {
        return isset($this->packetPool[$pid]) ? clone $this->packetPool[$pid] : null;
    }

    /**
     * @throws DataDecodeException
     */
    public function getPacketFromBuffer(string $buffer, ?Closure $onDebug = null): ?DataPacket {
        $serializer = new Marshall($buffer);
        $fieldNumber = 0;
        $wireType = 0;

        $type = PacketType::UNKNOWN;
        $subPayload = "";

        while ($serializer->hasMore()) {
            if (!$serializer->getTag($fieldNumber, $wireType)) {
                break;
            }

            if ($fieldNumber === 1 && $wireType === WireType::VARINT) {
                $type = $serializer->getUInt32();
            } elseif ($fieldNumber >= 2 && $fieldNumber <= 6 && $wireType === WireType::LENGTH_DELIMITED) {
                $subPayload = $serializer->getSubmessage();
            } else {
                $serializer->skipField($wireType);
            }
        }

        if ($type === PacketType::UNKNOWN) {
            throw new DataDecodeException("Packet buffer is missing packet type header");
        }

        $packet = $this->getPacketById($type);
        if ($packet === null) {
            throw new DataDecodeException("Unknown packet ID {$type}");
        }

        if ($subPayload !== "") {
            $subSerializer = new Marshall($subPayload);
            $packet->decode($subSerializer);

            $unread = $subSerializer->getUnreadLength();
            if ($unread > 0 && $onDebug !== null) {
                $onDebug("Still $unread unread bytes remaining after decoding " . $packet->getName() . ": " . bin2hex($subSerializer->getRemaining()));
            }
        }

        return $packet;
    }

    public function encodePacket(DataPacket $packet): string {
        $serializer = new Marshall();
        $serializer->putUInt32(1, $packet->pid());

        $subSerializer = new Marshall();
        $packet->encode($subSerializer);
        $subBytes = $subSerializer->getBuffer();

        $subFieldNumber = match ($packet->pid()) {
            PacketType::CLIENT_CREATION => 2,
            PacketType::VIOLATION_FLAG => 3,
            PacketType::CLIENT_XBOX_SWITCH => 4,
            PacketType::DISCONNECT => 5,
            PacketType::HEARTBEAT => 6,
            default => 0,
        };

        if ($subFieldNumber !== 0) {
            $serializer->putSubmessage($subFieldNumber, $subBytes);
        }

        return $serializer->getBuffer();
    }
}
