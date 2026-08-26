<?php

declare(strict_types=1);

namespace echidna\enum;

final class PacketType {
    public const UNKNOWN = 0;
    public const CLIENT_CREATION = 1;
    public const VIOLATION_FLAG = 2;
    public const CLIENT_XBOX_SWITCH = 3;
    public const DISCONNECT = 4;
    public const HEARTBEAT = 5;

    private function __construct() {}

    public static function toString(int $type): string {
        return match ($type) {
            self::CLIENT_CREATION => "CLIENT_CREATION",
            self::VIOLATION_FLAG => "VIOLATION_FLAG",
            self::CLIENT_XBOX_SWITCH => "CLIENT_XBOX_SWITCH",
            self::DISCONNECT => "DISCONNECT",
            self::HEARTBEAT => "HEARTBEAT",
            default => "UNKNOWN",
        };
    }
}
