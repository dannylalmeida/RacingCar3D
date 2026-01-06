CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -I/usr/include/glm -Iinclude -Icommon
LDFLAGS := -lGL -lglfw -lGLEW -lpthread
# OpenAL será linkado apenas se estiver disponível
# Para habilitar áudio, instale: sudo apt-get install libopenal-dev
# e descomente a linha abaixo:
LDFLAGS += -lopenal

# Directories
SRC_DIR := src
BUILD_DIR := build
OBJ_DIR := $(BUILD_DIR)/obj
BIN_DIR := $(BUILD_DIR)/bin

# Source files
SOURCES := $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS := $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SOURCES))
TARGET := $(BIN_DIR)/CarRacing3D

# Default target
all: $(TARGET)

# Create directories
$(BUILD_DIR) $(OBJ_DIR) $(BIN_DIR):
	mkdir -p $@

# Compile object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Link executable
$(TARGET): $(OBJECTS) | $(BIN_DIR)
	$(CXX) $(OBJECTS) -o $@ $(LDFLAGS)
	@echo "Build complete! Run with: $(TARGET)"

# Clean build
clean:
	rm -rf $(BUILD_DIR)

# Run the game
run: $(TARGET)
	cd $(CURDIR) && ./$(TARGET)

# Help
help:
	@echo "Available targets:"
	@echo "  all   - Build the project"
	@echo "  clean - Remove build directory"
	@echo "  run   - Build and run the game"

.PHONY: all clean run help
