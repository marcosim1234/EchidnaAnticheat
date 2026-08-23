#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace echidna {

enum class WireType : uint8_t {
    Varint = 0,
    Fixed64 = 1,
    LengthDelimited = 2,
    StartGroup = 3,
    EndGroup = 4,
    Fixed32 = 5
};

class ProtoWriter {
public:
    ProtoWriter() = default;

    void writeVarint(uint64_t value);
    void writeTag(uint32_t fieldNumber, WireType wireType);
    void writeInt32(uint32_t fieldNumber, int32_t value);
    void writeInt64(uint32_t fieldNumber, int64_t value);
    void writeUInt32(uint32_t fieldNumber, uint32_t value);
    void writeUInt64(uint32_t fieldNumber, uint64_t value);
    void writeBool(uint32_t fieldNumber, bool value);
    void writeString(uint32_t fieldNumber, const std::string& value);
    void writeBytes(uint32_t fieldNumber, const std::vector<uint8_t>& bytes);
    void writeRawMessage(uint32_t fieldNumber, const std::vector<uint8_t>& messageBytes);
    void writeRawBytes(const uint8_t* data, size_t length);

    const std::vector<uint8_t>& getBuffer() const { return buffer_; }
    std::vector<uint8_t> takeBuffer() { return std::move(buffer_); }
    void clear() { buffer_.clear(); }
    size_t size() const { return buffer_.size(); }

private:
    std::vector<uint8_t> buffer_;
};

class ProtoReader {
public:
    ProtoReader(const uint8_t* data, size_t size);
    explicit ProtoReader(const std::vector<uint8_t>& buffer);

    bool hasMore() const;
    bool readTag(uint32_t& fieldNumber, WireType& wireType);
    bool readVarint(uint64_t& value);
    bool readInt32(int32_t& value);
    bool readInt64(int64_t& value);
    bool readUInt32(uint32_t& value);
    bool readUInt64(uint64_t& value);
    bool readBool(bool& value);
    bool readString(std::string& value);
    bool readBytes(std::vector<uint8_t>& value);
    bool readSubMessage(std::vector<uint8_t>& messageBytes);
    bool skipField(WireType wireType);

    size_t getPosition() const { return offset_; }
    size_t getRemaining() const { return (offset_ < size_) ? (size_ - offset_) : 0; }

private:
    const uint8_t* data_;
    size_t size_;
    size_t offset_ = 0;
};

} // namespace echidna
