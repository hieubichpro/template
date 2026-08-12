#include "crypt.h"


namespace NativeAES {

// Bảng S-Box chuẩn của AES
static const unsigned char sbox[256] = {
    0x63, 0x7c, 0x77, 0x7b, 0xf2, 0x6b, 0x6f, 0xc5, 0x30, 0x01, 0x67, 0x2b, 0xfe, 0xd7, 0xab, 0x76,
    0xca, 0x82, 0xc9, 0x7d, 0xfa, 0x59, 0x47, 0xf0, 0xad, 0xd4, 0xa2, 0xaf, 0x9c, 0xa4, 0x72, 0xc0,
    0xb7, 0xfd, 0x93, 0x26, 0x36, 0x3f, 0xf7, 0xcc, 0x34, 0xa5, 0xe5, 0xf1, 0x71, 0xd8, 0x31, 0x15,
    0x04, 0xc7, 0x23, 0xc3, 0x18, 0x96, 0x05, 0x9a, 0x07, 0x12, 0x80, 0xe2, 0xeb, 0x27, 0xb2, 0x75,
    0x09, 0x83, 0x2c, 0x1a, 0x1b, 0x6e, 0x5a, 0xa0, 0x52, 0x3b, 0xd6, 0xb3, 0x29, 0xe3, 0x2f, 0x84,
    0x53, 0xd1, 0x00, 0xed, 0x20, 0xfc, 0xb1, 0x5b, 0x6a, 0xcb, 0xbe, 0x39, 0x4a, 0x4c, 0x58, 0xcf,
    0xd0, 0xef, 0xaa, 0xfb, 0x43, 0x4d, 0x33, 0x85, 0x45, 0xf9, 0x02, 0x7f, 0x50, 0x3c, 0x9f, 0xa8,
    0x51, 0xa3, 0x40, 0x8f, 0x92, 0x9d, 0x38, 0xf5, 0xbc, 0xb6, 0xda, 0x21, 0x10, 0xff, 0xf3, 0xd2,
    0xcd, 0x0c, 0x13, 0xec, 0x5f, 0x97, 0x44, 0x17, 0xc4, 0xa7, 0x7e, 0x3d, 0x64, 0x5d, 0x19, 0x73,
    0x60, 0x81, 0x4f, 0xdc, 0x22, 0x2a, 0x90, 0x88, 0x46, 0xee, 0xb8, 0x14, 0xde, 0x5e, 0x0b, 0xdb,
    0xe0, 0x32, 0x3a, 0x0a, 0x49, 0x06, 0x24, 0x5c, 0xc2, 0xd3, 0xac, 0x62, 0x91, 0x95, 0xe4, 0x79,
    0xe7, 0xc8, 0x37, 0x6d, 0x8d, 0xd5, 0x4e, 0xa9, 0x6c, 0x56, 0xf4, 0xea, 0x65, 0x7a, 0xae, 0x08,
    0xba, 0x78, 0x25, 0x2e, 0x1c, 0xa6, 0xb4, 0xc6, 0xe8, 0xdd, 0x74, 0x1f, 0x4b, 0xbd, 0x8b, 0x8a,
    0x70, 0x3e, 0xb5, 0x66, 0x48, 0x03, 0xf6, 0x0e, 0x61, 0x35, 0x57, 0xb9, 0x86, 0xc1, 0x1d, 0x9e,
    0xe1, 0xf8, 0x98, 0x11, 0x69, 0xd9, 0x8e, 0x94, 0x9b, 0x1e, 0x87, 0xe9, 0xce, 0x55, 0x28, 0xdf,
    0x8c, 0xa1, 0x89, 0x0d, 0xbf, 0xe6, 0x42, 0x68, 0x41, 0x99, 0x2d, 0x0f, 0xb0, 0x54, 0xbb, 0x16
};

static const unsigned char Rcon[11] = {
    0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1b, 0x36
};

// Hàm mở rộng khóa (Key Expansion) cho AES-128 ( cho 11 round keys)
void KeyExpansion(const unsigned char* key, unsigned char* roundKeys) {
    std::memcpy(roundKeys, key, 16);
    int bytesGenerated = 16;
    int rconIteration = 1;
    unsigned char temp[4];

    while (bytesGenerated < 176) {
        std::memcpy(temp, roundKeys + bytesGenerated - 4, 4);

        if (bytesGenerated % 16 == 0) {
            // RotWord
            unsigned char k = temp[0];
            temp[0] = temp[1];
            temp[1] = temp[2];
            temp[2] = temp[3];
            temp[3] = k;

            // SubWord
            temp[0] = sbox[temp[0]];
            temp[1] = sbox[temp[1]];
            temp[2] = sbox[temp[2]];
            temp[3] = sbox[temp[3]];

            // XOR với Rcon
            temp[0] ^= Rcon[rconIteration++];
        }

        for (int a = 0; a < 4; a++) {
            roundKeys[bytesGenerated] = roundKeys[bytesGenerated - 16] ^ temp[a];
            bytesGenerated++;
        }
    }
}

// Các thao tác cốt lõi của AES
void AddRoundKey(unsigned char state[4][4], const unsigned char* roundKey) {
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            state[r][c] ^= roundKey[c * 4 + r];
        }
    }
}

void SubBytes(unsigned char state[4][4]) {
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            state[r][c] = sbox[state[r][c]];
        }
    }
}

void ShiftRows(unsigned char state[4][4]) {
    unsigned char temp;
    // Row 1
    temp = state[1][0]; state[1][0] = state[1][1]; state[1][1] = state[1][2]; state[1][2] = state[1][3]; state[1][3] = temp;
    // Row 2
    temp = state[2][0]; state[2][0] = state[2][2]; state[2][2] = temp;
    temp = state[2][1]; state[2][1] = state[2][3]; state[2][3] = temp;
    // Row 3
    temp = state[3][3]; state[3][3] = state[3][2]; state[3][2] = state[3][1]; state[3][1] = state[3][0]; state[3][0] = temp;
}

#define xtime(x) ((x<<1) ^ (((x>>7) & 1) * 0x1b))
void MixColumns(unsigned char state[4][4]) {
    for (int i = 0; i < 4; i++) {
        unsigned char a = state[0][i];
        unsigned char b = state[1][i];
        unsigned char c = state[2][i];
        unsigned char d = state[3][i];
        
        state[0][i] = xtime(a) ^ xtime(b) ^ b ^ c ^ d;
        state[1][i] = a ^ xtime(b) ^ xtime(c) ^ c ^ d;
        state[2][i] = a ^ b ^ xtime(c) ^ xtime(d) ^ d;
        state[3][i] = xtime(a) ^ a ^ b ^ c ^ xtime(d);
    }
}

// Mã hóa đúng 1 block 16 bytes bằng AES-128
void EncryptBlock(const unsigned char in[16], unsigned char out[16], const unsigned char* roundKeys) {
    unsigned char state[4][4];
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            state[r][c] = in[c * 4 + r];
        }
    }

    AddRoundKey(state, roundKeys);

    for (int round = 1; round < 10; round++) {
        SubBytes(state);
        ShiftRows(state);
        MixColumns(state);
        AddRoundKey(state, roundKeys + round * 16);
    }

    SubBytes(state);
    ShiftRows(state);
    AddRoundKey(state, roundKeys + 10 * 16);

    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            out[c * 4 + r] = state[r][c];
        }
    }
}

// Tăng bộ đếm counter (Big Endian) cho AES-CTR giống Go (cipher.NewCTR)
void IncrementCounter(unsigned char counter[16]) {
    for (int i = 15; i >= 0; i--) {
        counter[i]++;
        if (counter[i] != 0) break;
    }
}

} // namespace NativeAES

// --- Triển khai 2 hàm theo đúng prototype bạn yêu cầu ---

void EncryptRC4(unsigned char* data, int dataLength, unsigned char* key, int keyLength) {
    if (dataLength <= 0 || data == nullptr) return;

    // 1. Padded Key (Mảng 16 bytes zero)
    unsigned char paddedKey[16] = {0};
    int copyLen = (keyLength < 16) ? keyLength : 16;
    if (key != nullptr && copyLen > 0) {
        std::memcpy(paddedKey, key, copyLen);
    }

    // 2. Mở rộng Key
    unsigned char roundKeys[176];
    NativeAES::KeyExpansion(paddedKey, roundKeys);

    // 3. Khởi tạo Counter IV (Mảng 16 bytes zero)
    unsigned char counter[16] = {0};
    unsigned char keystreamBlock[16];

    // 4. Xử lý CTR Stream Mode
    int remaining = dataLength;
    int offset = 0;

    while (remaining > 0) {
        // Mã hóa counter block để tạo ra Key Stream
        NativeAES::EncryptBlock(counter, keystreamBlock, roundKeys);

        int bytesToXor = (remaining < 16) ? remaining : 16;
        for (int i = 0; i < bytesToXor; i++) {
            data[offset + i] ^= keystreamBlock[i];
        }

        // Tăng counter cho block tiếp theo
        NativeAES::IncrementCounter(counter);

        remaining -= bytesToXor;
        offset += bytesToXor;
    }
}

void DecryptRC4(unsigned char* data, int dataLength, unsigned char* key, int keyLength) {
    // Chế độ CTR có tính chất mã hóa và giải mã là hoàn toàn giống nhau
    EncryptRC4(data, dataLength, key, keyLength);
}

// #include "Crypt.h"

// void RC4Init(unsigned char* key, unsigned char* S, int keyLength) {
//     int i, j = 0;
//     unsigned char temp;

//     for (i = 0; i < 256; i++) {
//         S[i] = (unsigned char)i;
//     }

//     for (i = 0; i < 256; i++) {
//         j = (j + S[i] + key[i % keyLength]) % 256;
//         temp = S[i];
//         S[i] = S[j];
//         S[j] = temp;
//     }
// }

// void RC4EncryptDecrypt(unsigned char* data, int dataLength, unsigned char* S) {
//     int i = 0, j = 0, k;
//     unsigned char temp;

//     for (k = 0; k < dataLength; k++) {
//         i = (i + 1) % 256;
//         j = (j + S[i]) % 256;

//         temp = S[i];
//         S[i] = S[j];
//         S[j] = temp;

//         data[k] ^= S[(S[i] + S[j]) % 256];
//     }
// }

// void EncryptRC4(unsigned char* data, int dataLength, unsigned char* key, int keyLength) {
//     unsigned char S[256];
//     RC4Init(key, S, keyLength);
//     RC4EncryptDecrypt(data, dataLength, S);
// }

// void DecryptRC4(unsigned char* data, int dataLength, unsigned char* key, int keyLength) {
//     EncryptRC4(data, dataLength, key, keyLength);
// }