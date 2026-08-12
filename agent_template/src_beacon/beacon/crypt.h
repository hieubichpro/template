#include <iostream>
#include <vector>
#include <cstring>
#include <string>
void EncryptRC4(unsigned char* data, int dataLength, unsigned char* key, int keyLength);
void DecryptRC4(unsigned char* data, int dataLength, unsigned char* key, int keyLength);