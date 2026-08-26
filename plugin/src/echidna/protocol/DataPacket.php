<?php

declare(strict_types=1);

namespace echidna\protocol;

abstract class DataPacket {
    public const NETWORK_ID = 0;

    public function pid(): int {
        return static::NETWORK_ID;
    }

    public function getName(): string {
        return (new \ReflectionClass($this))->getShortName();
    }

    public function decode(Marshall $in): void {
        $this->decodePayload($in);
    }

    public function encode(Marshall $out): void {
        $this->encodePayload($out);
    }

    abstract protected function decodePayload(Marshall $in): void;
    abstract protected function encodePayload(Marshall $out): void;

    abstract public function handle(PacketHandlerInterface $handler): bool;
}
