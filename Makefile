
# Compiler
CXX := g++
CXXFLAGS := -std=c++23 -Wall -Wextra -Wpedantic -Os -flto -fomit-frame-pointer

# Directories
BUILD_DIR := build
COMMON_DIR := common
COMPILER_DIR := compiler

# Include paths
INCLUDES := -I$(COMMON_DIR)/include \
            -I$(COMPILER_DIR)/include

# Source files
COMMON_SRC := $(wildcard $(COMMON_DIR)/src/*.cpp)
COMPILER_SRC := $(wildcard $(COMPILER_DIR)/src/*.cpp) \
                $(wildcard $(COMPILER_DIR)/src/frontend/*.cpp)

SOURCES := $(COMMON_SRC) $(COMPILER_SRC)

# Object files
OBJECTS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(SOURCES))

# Executable
TARGET := $(BUILD_DIR)/mai-compiler

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	@mkdir -p $(dir $@)
	$(CXX) $(OBJECTS) -o $@

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

# Include generated dependency files
-include $(OBJECTS:.o=.d)

clean:
	rm -rf $(BUILD_DIR)
