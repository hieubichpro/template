#include "BeaconPacker.h"
#include <cstring>

void BeaconPacker::addInt(int32_t val) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&val);
    m_buffer.insert(m_buffer.end(), p, p + sizeof(int32_t));
}

void BeaconPacker::addShort(int16_t val) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&val);
    m_buffer.insert(m_buffer.end(), p, p + sizeof(int16_t));
}

void BeaconPacker::addString(const std::string& str) {
    int32_t len = static_cast<int32_t>(str.length()) + 1; // Tính cả ký tự NULL kết thúc
    addInt(len);
    m_buffer.insert(m_buffer.end(), str.begin(), str.end());
    m_buffer.push_back('\0');
}

void BeaconPacker::addWString(const std::wstring& wstr) {
    int32_t len = static_cast<int32_t>((wstr.length() + 1) * sizeof(wchar_t));
    addInt(len);
    const uint8_t* p = reinterpret_cast<const uint8_t*>(wstr.c_str());
    m_buffer.insert(m_buffer.end(), p, p + len);
}

void BeaconPacker::addBytes(const uint8_t* data, size_t size) {
    addInt(static_cast<int32_t>(size));
    if (data && size > 0) {
        m_buffer.insert(m_buffer.end(), data, data + size);
    }
}

void BeaconPacker::clear() {
    m_buffer.clear();
}

std::vector<uint8_t> BeaconPacker::getBuffer() const {
    std::vector<uint8_t> packed;
    int32_t totalLen = static_cast<int32_t>(m_buffer.size());
    
    // Chèn 4-byte tổng độ dài dữ liệu vào đầu mảng cho BeaconDataParse
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&totalLen);
    packed.insert(packed.end(), p, p + sizeof(int32_t));
    packed.insert(packed.end(), m_buffer.begin(), m_buffer.end());
    
    return packed;
}