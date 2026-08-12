SOURCES := $(filter-out beacon/config.cpp, $(wildcard beacon/*.cpp))

CXX_X64 := x86_64-w64-mingw32-g++
ASM_SYNTAX := -masm=intel

BEACON_DIR := "beacon"
FILES_DIR := "files"
HTTP_DIST_DIR := "objects_http"


HTTP_OBJECTS_X64 := $(patsubst beacon/%.cpp, $(HTTP_DIST_DIR)/%.x64.o, $(SOURCES))


SECURITY_FLAGS := -fno-stack-protector \
                 -fno-strict-overflow \
                 -fno-delete-null-pointer-checks \
                 -fno-strict-aliasing \
                 -fno-builtin

OPTIMIZATION_FLAGS := -fno-exceptions \
                     -fno-unwind-tables \
                     -fno-asynchronous-unwind-tables

COMMON_FLAGS := -I $(BEACON_DIR) \
                -fpermissive \
                -w \
                $(ASM_SYNTAX) \
                -fPIC \
                $(SECURITY_FLAGS) \
                $(OPTIMIZATION_FLAGS)

# Miniz trim: disable stdio/archive/time/assert to eliminate CRT dependencies.
# Keeps zlib compress/uncompress for DnsCodec.
MINIZ_TRIM_FLAGS := -DMINIZ_NO_STDIO -DMINIZ_NO_ARCHIVE_APIS -DMINIZ_NO_ARCHIVE_WRITING_APIS -DMINIZ_NO_TIME -DMINIZ_NO_ASSERT

.PHONY: all clean pre x64
# .PHONY: all clean pre x64 x86

NPROC := $(shell nproc)
ifeq ($(MAKELEVEL), 0)
    MAKEFLAGS += -j$(NPROC) --no-print-directory
endif

# all: clean pre x64 x86
all: clean pre x64

pre:
	@mkdir -p $(HTTP_DIST_DIR)
# 	@ # http
	@ cp $(BEACON_DIR)/config.cpp $(HTTP_DIST_DIR)/config.cpp
	@ cp $(BEACON_DIR)/config.h $(HTTP_DIST_DIR)/config.h
# 	@ cp $(FILES_DIR)/stub.x64.bin $(HTTP_DIST_DIR)/stub.x64.bin
# 	@ cp $(FILES_DIR)/stub.x86.bin $(HTTP_DIST_DIR)/stub.x86.bin


clean:
	@rm -rf $(HTTP_DIST_DIR) 
	@mkdir -p $(HTTP_DIST_DIR)

x64: $(HTTP_OBJECTS_X64) #$(SMB_OBJECTS_X64) $(TCP_OBJECTS_X64) $(DNS_OBJECTS_X64)
# 	@ # http
# 	@$(CXX_X64) -c $(COMMON_FLAGS) $(BEACON_DIR)/main.cpp -D BEACON_HTTP -D DEBUG -o $(HTTP_DIST_DIR)/main_debug.x64.o
# 	@$(CXX_X64) -c $(COMMON_FLAGS) $(BEACON_DIR)/main.cpp -D BEACON_HTTP -D BUILD_SVC -o $(HTTP_DIST_DIR)/main_service.x64.o
	@$(CXX_X64) -c $(COMMON_FLAGS) $(BEACON_DIR)/main.cpp -D_WIN32_WINNT=0x0600 -D BEACON_HTTP -D BUILD_DLL -o $(HTTP_DIST_DIR)/main_dll.x64.o
# 	@$(CXX_X64) -c $(COMMON_FLAGS) $(BEACON_DIR)/main.cpp -D BEACON_HTTP -D BUILD_SHELLCODE -o $(HTTP_DIST_DIR)/main_shellcode.x64.o
# 	@rm -f $(HTTP_DIST_DIR)/ConnectorSMB.x64.o $(HTTP_DIST_DIR)/ConnectorTCP.x64.o $(HTTP_DIST_DIR)/ConnectorDNS.x64.o


# x64: $(HTTP_OBJECTS_X64)
# 	@$(CXX_X64) -c $(COMMON_FLAGS) $(BEACON_DIR)/main.cpp -D BEACON_HTTP -o $(HTTP_DIST_DIR)/main_debug.x64.o


$(HTTP_DIST_DIR)/%.x64.o: beacon/%.cpp
	@$(CXX_X64) -c $(COMMON_FLAGS) -D BEACON_HTTP -D DEBUG -c $< -o $@



# # Miniz: compile with trim macros for ALL beacon types to eliminate CRT deps
# $(HTTP_DIST_DIR)/miniz.x64.o: beacon/miniz.cpp
# 	@$(CXX_X64) -c $(COMMON_FLAGS) -D BEACON_HTTP $(MINIZ_TRIM_FLAGS) -c $< -o $@

