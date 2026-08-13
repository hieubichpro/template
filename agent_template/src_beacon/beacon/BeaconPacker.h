#pragma once

#include <vector>
#include <string>
#include <cstdint>

class BeaconPacker {
public:
    BeaconPacker() = default;
    ~BeaconPacker() = default;

    // Đóng gói số nguyên 4-byte (int)
    void addInt(int32_t val);

    // Đóng gói số nguyên 2-byte (short)
    void addShort(int16_t val);

    // Đóng gói chuỗi ASCII/ANSI (char*)
    void addString(const std::string& str);

    // Đóng gói chuỗi Wide String (wchar_t*)
    void addWString(const std::wstring& wstr);

    // Đóng gói mảng byte thô (Raw binary data)
    void addBytes(const uint8_t* data, size_t size);

    // Xóa dữ liệu trong buffer
    void clear();

    // Lấy buffer hoàn chỉnh đã được chèn 4-byte Total Length ở đầu
    std::vector<uint8_t> getBuffer() const;

private:
    std::vector<uint8_t> m_buffer;
};