#pragma once

#include <windows.h>
#include <vector>
#include <string>
#include <functional>
#include <unordered_map>
#include <cstdint>

// Cấu trúc Data Parser chuẩn của Beacon
typedef struct {
    char* original;
    char* buffer;
    int   length;
    int   size;
} datap;

// Cấu trúc Format Buffer chuẩn của Beacon
typedef struct {
    char* original;
    char* buffer;
    int   length;
    int   size;
} formatp;

class BofLoader {
public:
    using OutputCallback = std::function<void(int type, const std::string& output)>;

    BofLoader() = default;
    ~BofLoader();

    void SetOutputCallback(OutputCallback cb);

    bool Run(const std::vector<uint8_t>& bofBuffer, 
             const std::string& entrypoint = "go", 
             const std::vector<uint8_t>& args = {});

private:
    static thread_local BofLoader* g_activeLoader;

    OutputCallback m_outputCallback;
    std::vector<void*> m_allocatedSections;

    void Cleanup();
    void PushOutput(int type, const std::string& msg);

// Token & Elevation APIs
    static BOOL BeaconUseTokenStub(HANDLE token);
    static void BeaconRevertTokenStub();
    static BOOL BeaconIsAdminStub();


    static BOOL  BeaconAddValueStub(const char* key, void* ptr);
    static void* BeaconGetValueStub(const char* key);
    static BOOL  BeaconRemoveValueStub(const char* key);

    // Beacon Output Stubs
    static void BeaconPrintfStub(int type, const char* fmt, ...);
    static void BeaconOutputStub(int type, const char* data, int len);

    // Beacon Data API Stubs
    static void  BeaconDataParseStub(datap* parser, char* buffer, int size);
    static char* BeaconDataExtractStub(datap* parser, int* size);
    static int   BeaconDataIntStub(datap* parser);
    static short BeaconDataShortStub(datap* parser);
    static int   BeaconDataLengthStub(datap* parser);

    // Beacon Format API Stubs
    static void  BeaconFormatAllocStub(formatp* format, int maxsz);
    static void  BeaconFormatResetStub(formatp* format);
    static void  BeaconFormatFreeStub(formatp* format);
    static void  BeaconFormatAppendStub(formatp* format, char* text, int len);
    static void  BeaconFormatPrintfStub(formatp* format, const char* fmt, ...);
    static char* BeaconFormatToStringStub(formatp* format, int* size);
    static void  BeaconFormatIntStub(formatp* format, int value);

    void* ResolveSymbol(const std::string& symName);
    bool ParseAndExecute(const uint8_t* bofData, size_t bofSize, 
                        const std::string& entrypoint, 
                        const std::vector<uint8_t>& args);
};