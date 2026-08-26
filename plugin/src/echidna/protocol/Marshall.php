<?php

declare(strict_types=1);

namespace echidna\protocol;

use echidna\enum\WireType;
use pmmp\encoding\ByteBufferReader;
use pmmp\encoding\ByteBufferWriter;
use pmmp\encoding\DataDecodeException;
use pmmp\encoding\VarInt;

final class Marshall {
    private ByteBufferReader $reader;
    private ByteBufferWriter $writer;

    public function __construct(string $buffer = "") {
        $this->reader = new ByteBufferReader($buffer);
        $this->writer = new ByteBufferWriter();
    }

    public static function fromReader(ByteBufferReader $reader): self {
        $serializer = new self();
        $serializer->reader = $reader;
        return $serializer;
    }

    public static function fromWriter(ByteBufferWriter $writer): self {
        $serializer = new self();
        $serializer->writer = $writer;
        return $serializer;
    }

    public function getReader(): ByteBufferReader {
        return $this->reader;
    }

    public function getWriter(): ByteBufferWriter {
        return $this->writer;
    }

    public function getBuffer(): string {
        return $this->writer->getData();
    }

    public function getUnreadLength(): int {
        return $this->reader->getUnreadLength();
    }

    public function getRemaining(): string {
        $unread = $this->reader->getUnreadLength();
        if ($unread <= 0) {
            return "";
        }
        $offset = $this->reader->getOffset();
        $data = $this->reader->readByteArray($unread);
        $this->reader->setOffset($offset);
        return $data;
    }

    public function hasMore(): bool {
        return $this->reader->getUnreadLength() > 0;
    }

    public function putVarInt(int $value): void {
        VarInt::writeUnsignedLong($this->writer, $value);
    }

    public function getVarInt(): int {
        if ($this->reader->getUnreadLength() <= 0) {
            throw new DataDecodeException("Unexpected EOF while reading VarInt");
        }
        return VarInt::readUnsignedLong($this->reader);
    }

    public function putTag(int $fieldNumber, int $wireType): void {
        $this->putVarInt(($fieldNumber << 3) | ($wireType & 0x07));
    }

    public function getTag(int &$fieldNumber, int &$wireType): bool {
        if ($this->reader->getUnreadLength() <= 0) {
            return false;
        }
        $tag = $this->getVarInt();
        $fieldNumber = $tag >> 3;
        $wireType = $tag & 0x07;
        return true;
    }

    public function putUInt32(int $fieldNumber, int $value): void {
        $this->putTag($fieldNumber, WireType::VARINT);
        $this->putVarInt($value & 0xFFFFFFFF);
    }

    public function getUInt32(): int {
        return $this->getVarInt() & 0xFFFFFFFF;
    }

    public function putUInt64(int $fieldNumber, int $value): void {
        $this->putTag($fieldNumber, WireType::VARINT);
        $this->putVarInt($value);
    }

    public function getUInt64(): int {
        return $this->getVarInt();
    }

    public function putString(int $fieldNumber, string $value): void {
        $this->putTag($fieldNumber, WireType::LENGTH_DELIMITED);
        $this->putVarInt(strlen($value));
        $this->writer->writeByteArray($value);
    }

    public function getString(): string {
        $length = $this->getVarInt();
        if ($length === 0) {
            return "";
        }
        if ($length < 0 || $length > $this->reader->getUnreadLength()) {
            throw new DataDecodeException("String length {$length} exceeds unread buffer length {$this->reader->getUnreadLength()}");
        }
        return $this->reader->readByteArray($length);
    }

    public function putSubmessage(int $fieldNumber, string $submessageBytes): void {
        $this->putTag($fieldNumber, WireType::LENGTH_DELIMITED);
        $this->putVarInt(strlen($submessageBytes));
        $this->writer->writeByteArray($submessageBytes);
    }

    public function getSubmessage(): string {
        return $this->getString();
    }

    public function skipField(int $wireType): void {
        switch ($wireType) {
            case WireType::VARINT:
                $this->getVarInt();
                break;
            case WireType::FIXED64:
                if ($this->reader->getUnreadLength() < 8) {
                    throw new DataDecodeException("Unexpected EOF while skipping FIXED64");
                }
                $this->reader->readByteArray(8);
                break;
            case WireType::LENGTH_DELIMITED:
                $len = $this->getVarInt();
                if ($len > 0) {
                    if ($len > $this->reader->getUnreadLength()) {
                        throw new DataDecodeException("Unexpected EOF while skipping LENGTH_DELIMITED (length: {$len})");
                    }
                    $this->reader->readByteArray($len);
                }
                break;
            case WireType::FIXED32:
                if ($this->reader->getUnreadLength() < 4) {
                    throw new DataDecodeException("Unexpected EOF while skipping FIXED32");
                }
                $this->reader->readByteArray(4);
                break;
            default:
                throw new DataDecodeException("Unknown wire type {$wireType}");
        }
    }
}
