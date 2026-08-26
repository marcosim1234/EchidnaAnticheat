<?php

declare(strict_types=1);

namespace echidna\enum;

final class WireType {
    public const VARINT = 0;
    public const FIXED64 = 1;
    public const LENGTH_DELIMITED = 2;
    public const START_GROUP = 3;
    public const END_GROUP = 4;
    public const FIXED32 = 5;

    private function __construct() {}
}
