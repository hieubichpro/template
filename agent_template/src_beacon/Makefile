# --- Cấu hình Compiler & Toolchain ---
CC_X64 := x86_64-w64-mingw32-gcc
CXX_X64 := x86_64-w64-mingw32-g++
ASM_SYNTAX := -masm=intel

# Không bọc dấu ngoặc kép quanh tên thư mục trong Make
BEACON_DIR := beacon
FILES_DIR := files
HTTP_DIST_DIR := objects_http

# --- Quét Source files (C và C++) ---
SOURCES_CPP := $(filter-out $(BEACON_DIR)/config.cpp, $(wildcard $(BEACON_DIR)/*.cpp))
SOURCES_C   := $(filter-out $(BEACON_DIR)/config.c, $(wildcard $(BEACON_DIR)/*.c))

# --- Chuyển đổi thành Object files (.x64.o) ---
HTTP_OBJECTS_X64 := $(patsubst $(BEACON_DIR)/%.cpp, $(HTTP_DIST_DIR)/%.x64.o, $(SOURCES_CPP)) \
                    $(patsubst $(BEACON_DIR)/%.c, $(HTTP_DIST_DIR)/%.x64.o, $(SOURCES_C))

# --- Compiler Flags ---
SECURITY_FLAGS := -fno-stack-protector \
                  -fno-strict-overflow \
                  -fno-delete-null-pointer-checks \
                  -fno-strict-aliasing \
                  -fno-builtin

OPTIMIZATION_FLAGS := -fno-exceptions \
                      -fno-unwind-tables \
                      -fno-asynchronous-unwind-tables

COMMON_FLAGS := -I$(BEACON_DIR) \
                -fpermissive \
                -w \
                $(ASM_SYNTAX) \
                -fPIC \
                $(SECURITY_FLAGS) \
                $(OPTIMIZATION_FLAGS)

MINIZ_TRIM_FLAGS := -DMINIZ_NO_STDIO -DMINIZ_NO_ARCHIVE_APIS -DMINIZ_NO_ARCHIVE_WRITING_APIS -DMINIZ_NO_TIME -DMINIZ_NO_ASSERT

.PHONY: all clean pre x64

NPROC := $(shell nproc)
ifeq ($(MAKELEVEL), 0)
    MAKEFLAGS += -j$(NPROC) --no-print-directory
endif

all: clean pre x64

pre:
	@mkdir -p $(HTTP_DIST_DIR)
	@cp $(BEACON_DIR)/config.cpp $(HTTP_DIST_DIR)/config.cpp 2>/dev/null || true
	@cp $(BEACON_DIR)/config.h $(HTTP_DIST_DIR)/config.h 2>/dev/null || true

clean:
	@rm -rf $(HTTP_DIST_DIR)
	@mkdir -p $(HTTP_DIST_DIR)

x64: $(HTTP_OBJECTS_X64)
	@$(CXX_X64) -c $(COMMON_FLAGS) $(BEACON_DIR)/main.cpp -D_WIN32_WINNT=0x0600 -D BEACON_HTTP -D BUILD_DLL -o $(HTTP_DIST_DIR)/main_dll.x64.o

# Pattern Rule biên dịch file C++
$(HTTP_DIST_DIR)/%.x64.o: $(BEACON_DIR)/%.cpp
	@$(CXX_X64) $(COMMON_FLAGS) -D BEACON_HTTP -D DEBUG -c $< -o $@

# Pattern Rule biên dịch file C thuần
$(HTTP_DIST_DIR)/%.x64.o: $(BEACON_DIR)/%.c
	@$(CC_X64) $(COMMON_FLAGS) -D BEACON_HTTP -D DEBUG -c $< -o $@