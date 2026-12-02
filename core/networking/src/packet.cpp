#include <sixm/networking/packet.hpp>
#include <sixm/networking/message_ids.hpp>
#include <cstring>

namespace sixm::networking {

// -----------------------------------------------------------------------------
// Packet Implementation
// -----------------------------------------------------------------------------
Packet::Packet() : data_(1024), read_pos_(0), write_pos_(0) {
    // Reserve space for header
    write_pos_ = sizeof(Header);
}

Packet::Packet(ENetPacket* enet_packet) {
    data_.assign(static_cast<const uint8*>(enet_packet->data),
                 static_cast<const uint8*>(enet_packet->data) + enet_packet->dataLength);
    read_pos_ = sizeof(Header);
    write_pos_ = data_.size();
}

Packet::Packet(uint16 msg_type) : data_(1024), read_pos_(0), write_pos_(0) {
    write_pos_ = sizeof(Header);
    SetMessageType(msg_type);
}

Packet& Packet::operator=(ENetPacket* enet_packet) {
    data_.assign(static_cast<const uint8*>(enet_packet->data),
                 static_cast<const uint8*>(enet_packet->data) + enet_packet->dataLength);
    read_pos_ = sizeof(Header);
    write_pos_ = data_.size();
    return *this;
}

void Packet::Reset(uint16 msg_type) {
    data_.clear();
    data_.resize(1024);
    read_pos_ = sizeof(Header);
    write_pos_ = sizeof(Header);
    SetMessageType(msg_type);
}

void Packet::EnsureCapacity(size_t additional) {
    if (write_pos_ + additional > data_.size()) {
        data_.resize((write_pos_ + additional) * 2);
    }
}

// Header access
Packet::Header* Packet::GetHeader() noexcept {
    return reinterpret_cast<Header*>(data_.data());
}

const Packet::Header* Packet::GetHeader() const noexcept {
    return reinterpret_cast<const Header*>(data_.data());
}

uint16 Packet::GetMessageType() const noexcept {
    return GetHeader()->msg_type;
}

void Packet::SetMessageType(uint16 type) noexcept {
    GetHeader()->msg_type = type;
}

uint16 Packet::GetSequence() const noexcept {
    return GetHeader()->sequence;
}

void Packet::SetSequence(uint16 seq) noexcept {
    GetHeader()->sequence = seq;
}

uint32 Packet::GetFlags() const noexcept {
    return GetHeader()->flags;
}

void Packet::SetFlags(uint32 flags) noexcept {
    GetHeader()->flags = flags;
}

uint32 Packet::GetTimestamp() const noexcept {
    return GetHeader()->timestamp;
}

void Packet::SetTimestamp(uint32 ts) noexcept {
    GetHeader()->timestamp = ts;
}

// Write primitives
Packet& Packet::WriteBool(bool value) {
    EnsureCapacity(1);
    data_[write_pos_++] = value ? 1 : 0;
    return *this;
}

Packet& Packet::WriteInt8(int8_t value) {
    EnsureCapacity(1);
    data_[write_pos_++] = static_cast<uint8>(value);
    return *this;
}

Packet& Packet::WriteUInt8(uint8_t value) {
    EnsureCapacity(1);
    data_[write_pos_++] = value;
    return *this;
}

Packet& Packet::WriteInt16(int16_t value) {
    EnsureCapacity(2);
    *reinterpret_cast<int16_t*>(data_.data() + write_pos_) = value;
    write_pos_ += 2;
    return *this;
}

Packet& Packet::WriteUInt16(uint16_t value) {
    EnsureCapacity(2);
    *reinterpret_cast<uint16_t*>(data_.data() + write_pos_) = value;
    write_pos_ += 2;
    return *this;
}

Packet& Packet::WriteInt32(int32_t value) {
    EnsureCapacity(4);
    *reinterpret_cast<int32_t*>(data_.data() + write_pos_) = value;
    write_pos_ += 4;
    return *this;
}

Packet& Packet::WriteUInt32(uint32_t value) {
    EnsureCapacity(4);
    *reinterpret_cast<uint32_t*>(data_.data() + write_pos_) = value;
    write_pos_ += 4;
    return *this;
}

Packet& Packet::WriteInt64(int64_t value) {
    EnsureCapacity(8);
    *reinterpret_cast<int64_t*>(data_.data() + write_pos_) = value;
    write_pos_ += 8;
    return *this;
}

Packet& Packet::WriteUInt64(uint64_t value) {
    EnsureCapacity(8);
    *reinterpret_cast<uint64_t*>(data_.data() + write_pos_) = value;
    write_pos_ += 8;
    return *this;
}

Packet& Packet::WriteFloat(float value) {
    EnsureCapacity(4);
    *reinterpret_cast<float*>(data_.data() + write_pos_) = value;
    write_pos_ += 4;
    return *this;
}

Packet& Packet::WriteDouble(double value) {
    EnsureCapacity(8);
    *reinterpret_cast<double*>(data_.data() + write_pos_) = value;
    write_pos_ += 8;
    return *this;
}

Packet& Packet::WriteString(std::string_view value) {
    WriteUInt16(static_cast<uint16_t>(value.size()));
    EnsureCapacity(value.size());
    std::memcpy(data_.data() + write_pos_, value.data(), value.size());
    write_pos_ += value.size();
    return *this;
}

Packet& Packet::WriteBytes(std::string_view value) {
    WriteUInt32(static_cast<uint32_t>(value.size()));
    EnsureCapacity(value.size());
    std::memcpy(data_.data() + write_pos_, value.data(), value.size());
    write_pos_ += value.size();
    return *this;
}

Packet& Packet::WriteVector3(const Vector3& value) {
    WriteFloat(value.x);
    WriteFloat(value.y);
    WriteFloat(value.z);
    return *this;
}

Packet& Packet::WriteVector4(const Vector4& value) {
    WriteFloat(value.x);
    WriteFloat(value.y);
    WriteFloat(value.z);
    WriteFloat(value.w);
    return *this;
}

// Read primitives
bool Packet::ReadBool() {
    if (read_pos_ + 1 > data_.size()) return false;
    return data_[read_pos_++] != 0;
}

int8_t Packet::ReadInt8() {
    if (read_pos_ + 1 > data_.size()) return 0;
    return static_cast<int8_t>(data_[read_pos_++]);
}

uint8_t Packet::ReadUInt8() {
    if (read_pos_ + 1 > data_.size()) return 0;
    return data_[read_pos_++];
}

int16_t Packet::ReadInt16() {
    if (read_pos_ + 2 > data_.size()) return 0;
    int16_t value = *reinterpret_cast<int16_t*>(data_.data() + read_pos_);
    read_pos_ += 2;
    return value;
}

uint16_t Packet::ReadUInt16() {
    if (read_pos_ + 2 > data_.size()) return 0;
    uint16_t value = *reinterpret_cast<uint16_t*>(data_.data() + read_pos_);
    read_pos_ += 2;
    return value;
}

int32_t Packet::ReadInt32() {
    if (read_pos_ + 4 > data_.size()) return 0;
    int32_t value = *reinterpret_cast<int32_t*>(data_.data() + read_pos_);
    read_pos_ += 4;
    return value;
}

uint32_t Packet::ReadUInt32() {
    if (read_pos_ + 4 > data_.size()) return 0;
    uint32_t value = *reinterpret_cast<uint32_t*>(data_.data() + read_pos_);
    read_pos_ += 4;
    return value;
}

int64_t Packet::ReadInt64() {
    if (read_pos_ + 8 > data_.size()) return 0;
    int64_t value = *reinterpret_cast<int64_t*>(data_.data() + read_pos_);
    read_pos_ += 8;
    return value;
}

uint64_t Packet::ReadUInt64() {
    if (read_pos_ + 8 > data_.size()) return 0;
    uint64_t value = *reinterpret_cast<uint64_t*>(data_.data() + read_pos_);
    read_pos_ += 8;
    return value;
}

float Packet::ReadFloat() {
    if (read_pos_ + 4 > data_.size()) return 0.0f;
    float value = *reinterpret_cast<float*>(data_.data() + read_pos_);
    read_pos_ += 4;
    return value;
}

double Packet::ReadDouble() {
    if (read_pos_ + 8 > data_.size()) return 0.0;
    double value = *reinterpret_cast<double*>(data_.data() + read_pos_);
    read_pos_ += 8;
    return value;
}

std::string Packet::ReadString() {
    uint16_t len = ReadUInt16();
    if (read_pos_ + len > data_.size()) return "";
    std::string result(reinterpret_cast<char*>(data_.data() + read_pos_), len);
    read_pos_ += len;
    return result;
}

std::vector<uint8_t> Packet::ReadBytes() {
    uint32_t len = ReadUInt32();
    if (read_pos_ + len > data_.size()) return {};
    std::vector<uint8_t> result(data_.data() + read_pos_, data_.data() + read_pos_ + len);
    read_pos_ += len;
    return result;
}

Vector3 Packet::ReadVector3() {
    Vector3 v;
    v.x = ReadFloat();
    v.y = ReadFloat();
    v.z = ReadFloat();
    return v;
}

Vector4 Packet::ReadVector4() {
    Vector4 v;
    v.x = ReadFloat();
    v.y = ReadFloat();
    v.z = ReadFloat();
    v.w = ReadFloat();
    return v;
}

// Serialization helpers
Packet& Packet::operator<<(bool value) { return WriteBool(value); }
Packet& Packet::operator<<(int8_t value) { return WriteInt8(value); }
Packet& Packet::operator<<(uint8_t value) { return WriteUInt8(value); }
Packet& Packet::operator<<(int16_t value) { return WriteInt16(value); }
Packet& Packet::operator<<(uint16_t value) { return WriteUInt16(value); }
Packet& Packet::operator<<(int32_t value) { return WriteInt32(value); }
Packet& Packet::operator<<(uint32_t value) { return WriteUInt32(value); }
Packet& Packet::operator<<(int64_t value) { return WriteInt64(value); }
Packet& Packet::operator<<(uint64_t value) { return WriteUInt64(value); }
Packet& Packet::operator<<(float value) { return WriteFloat(value); }
Packet& Packet::operator<<(double value) { return WriteDouble(value); }
Packet& Packet::operator<<(std::string_view value) { return WriteString(value); }
Packet& Packet::operator<<(const Vector3& value) { return WriteVector3(value); }
Packet& Packet::operator<<(const Vector4& value) { return WriteVector4(value); }

Packet& Packet::operator>>(bool& value) { value = ReadBool(); return *this; }
Packet& Packet::operator>>(int8_t& value) { value = ReadInt8(); return *this; }
Packet& Packet::operator>>(uint8_t& value) { value = ReadUInt8(); return *this; }
Packet& Packet::operator>>(int16_t& value) { value = ReadInt16(); return *this; }
Packet& Packet::operator>>(uint16_t& value) { value = ReadUInt16(); return *this; }
Packet& Packet::operator>>(int32_t& value) { value = ReadInt32(); return *this; }
Packet& Packet::operator>>(uint32_t& value) { value = ReadUInt32(); return *this; }
Packet& Packet::operator>>(int64_t& value) { value = ReadInt64(); return *this; }
Packet& Packet::operator>>(uint64_t& value) { value = ReadUInt64(); return *this; }
Packet& Packet::operator>>(float& value) { value = ReadFloat(); return *this; }
Packet& Packet::operator>>(double& value) { value = ReadDouble(); return *this; }
Packet& Packet::operator>>(std::string& value) { value = ReadString(); return *this; }
Packet& Packet::operator>>(Vector3& value) { value = ReadVector3(); return *this; }
Packet& Packet::operator>>(Vector4& value) { value = ReadVector4(); return *this; }

} // namespace sixm::networking