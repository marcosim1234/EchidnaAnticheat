<?php

declare(strict_types=1);

namespace echidna\enum;

final class DisconnectReason {
    public const UNKNOWN = 0;
    public const CLIENT_STOP = 1;
    public const GAME_EXIT = 2;
    public const SERVER_TERMINATE = 3;
    public const VIOLATION_KICK = 4;

    private function __construct() {}

    public static function toString(int $reason): string {
        return match ($reason) {
            self::CLIENT_STOP => "CLIENT_STOP",
            self::GAME_EXIT => "GAME_EXIT",
            self::SERVER_TERMINATE => "SERVER_TERMINATE",
            self::VIOLATION_KICK => "VIOLATION_KICK",
            default => "UNKNOWN",
        };
    }
}
