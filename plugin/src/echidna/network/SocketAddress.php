<?php

declare(strict_types=1);

namespace echidna\network;

final class SocketAddress {
    public function __construct(
        readonly public string $ip,
        readonly public int $port
    ) {}

    public function toString(): string {
        return "$this->ip:$this->port";
    }

    public function __toString(): string {
        return $this->toString();
    }

    public function equals(SocketAddress $other): bool {
        return $this->ip === $other->ip && $this->port === $other->port;
    }
}
