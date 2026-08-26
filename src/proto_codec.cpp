#include "echidna/proto_codec.h"

#include <cstring>
#include <stdexcept>

namespace echidna {

void ProtoWriter::writeVarint(uint64_t value) {
    uint8_t buf[10];
    size_t len = 0;
    while (value >= 0x80) {
        buf[len++] = static_cast<uint8_t>((value & 0x7F) | 0x80);
        value >>= 7;
    }
    buf[len++] = static_cast<uint8_t>(value);
    buffer_.insert(buffer_.end(), buf, buf + len);
}

void ProtoWriter::writeTag(uint32_t fieldNumber, WireType wireType) {
    uint32_t key = (fieldNumber << 3) | static_cast<uint32_t>(wireType);
    writeVarint(key);
}

void ProtoWriter::writeInt32(uint32_t fieldNumber, int32_t value) {
    writeTag(fieldNumber, WireType::Varint);
    writeVarint(static_cast<uint64_t>(static_cast<int64_t>(value)));
}

void ProtoWriter::writeInt64(uint32_t fieldNumber, int64_t value) {
    writeTag(fieldNumber, WireType::Varint);
    writeVarint(static_cast<uint64_t>(value));
}

void ProtoWriter::writeUInt32(uint32_t fieldNumber, uint32_t value) {
    writeTag(fieldNumber, WireType::Varint);
    writeVarint(value);
}

void ProtoWriter::writeUInt64(uint32_t fieldNumber, uint64_t value) {
    writeTag(fieldNumber, WireType::Varint);
    writeVarint(value);
}

void ProtoWriter::writeBool(uint32_t fieldNumber, bool value) {
    writeTag(fieldNumber, WireType::Varint);
    writeVarint(value ? 1 : 0);
}

void ProtoWriter::writeString(uint32_t fieldNumber, const std::string& value) {
    writeTag(fieldNumber, WireType::LengthDelimited);
    writeVarint(value.size());
    buffer_.insert(buffer_.end(), value.begin(), value.end());
}

void ProtoWriter::writeBytes(uint32_t fieldNumber, const std::vector<uint8_t>& bytes) {
    writeTag(fieldNumber, WireType::LengthDelimited);
    writeVarint(bytes.size());
    buffer_.insert(buffer_.end(), bytes.begin(), bytes.end());
}

void ProtoWriter::writeRawMessage(uint32_t fieldNumber, const std::vector<uint8_t>& messageBytes) {
    writeTag(fieldNumber, WireType::LengthDelimited);
    writeVarint(messageBytes.size());
    buffer_.insert(buffer_.end(), messageBytes.begin(), messageBytes.end());
}

void ProtoWriter::writeRawBytes(const uint8_t* data, size_t length) {
    if (data && length > 0) {
        buffer_.insert(buffer_.end(), data, data + length);
    }
}

ProtoReader::ProtoReader(const uint8_t* data, size_t size)
    : data_(data), size_(size), offset_(0) {}

ProtoReader::ProtoReader(const std::vector<uint8_t>& buffer)
    : data_(buffer.data()), size_(buffer.size()), offset_(0) {}

bool ProtoReader::hasMore() const {
    return offset_ < size_;
}

bool ProtoReader::readTag(uint32_t& fieldNumber, WireType& wireType) {
    uint64_t key = 0;
    if (!readVarint(key)) {
        return false;
    }
    fieldNumber = static_cast<uint32_t>(key >> 3);
    wireType = static_cast<WireType>(key & 0x07);
    return true;
}

bool ProtoReader::readVarint(uint64_t& value) {
    if (offset_ >= size_) {
        return false;
    }
    uint8_t first = data_[offset_++];
    if ((first & 0x80) == 0) {
        value = first;
        return true;
    }
    value = (first & 0x7F);
    uint32_t shift = 7;
    while (offset_ < size_ && shift < 64) {
        uint8_t b = data_[offset_++];
        value |= static_cast<uint64_t>(b & 0x7F) << shift;
        if ((b & 0x80) == 0) {
            return true;
        }
        shift += 7;
    }
    return false;
}

bool ProtoReader::readInt32(int32_t& value) {
    uint64_t v = 0;
    if (!readVarint(v)) return false;
    value = static_cast<int32_t>(v);
    return true;
}

bool ProtoReader::readInt64(int64_t& value) {
    uint64_t v = 0;
    if (!readVarint(v)) return false;
    value = static_cast<int64_t>(v);
    return true;
}

bool ProtoReader::readUInt32(uint32_t& value) {
    uint64_t v = 0;
    if (!readVarint(v)) return false;
    value = static_cast<uint32_t>(v);
    return true;
}

bool ProtoReader::readUInt64(uint64_t& value) {
    return readVarint(value);
}

bool ProtoReader::readBool(bool& value) {
    uint64_t v = 0;
    if (!readVarint(v)) return false;
    value = (v != 0);
    return true;
}

bool ProtoReader::readString(std::string& value) {
    uint64_t length = 0;
    if (!readVarint(length)) return false;
    if (offset_ + length > size_) return false;
    value.assign(reinterpret_cast<const char*>(data_ + offset_), static_cast<size_t>(length));
    offset_ += static_cast<size_t>(length);
    return true;
}

bool ProtoReader::readBytes(std::vector<uint8_t>& value) {
    uint64_t length = 0;
    if (!readVarint(length)) return false;
    if (offset_ + length > size_) return false;
    value.assign(data_ + offset_, data_ + offset_ + length);
    offset_ += static_cast<size_t>(length);
    return true;
}

bool ProtoReader::readSubMessage(std::vector<uint8_t>& messageBytes) {
    return readBytes(messageBytes);
}

bool ProtoReader::skipField(WireType wireType) {
    switch (wireType) {
        case WireType::Varint: {
            uint64_t dummy = 0;
            return readVarint(dummy);
        }
        case WireType::Fixed64: {
            if (offset_ + 8 > size_) return false;
            offset_ += 8;
            return true;
        }
        case WireType::LengthDelimited: {
            uint64_t length = 0;
            if (!readVarint(length)) return false;
            if (offset_ + length > size_) return false;
            offset_ += static_cast<size_t>(length);
            return true;
        }
        case WireType::Fixed32: {
            if (offset_ + 4 > size_) return false;
            offset_ += 4;
            return true;
        }
        default:
            return false;
    }
}

} // namespace echidna
