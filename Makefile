BUILD_DIR := build
TARGET := particleGravity

ifeq ($(shell uname),Darwin)
QT_PREFIX := $(shell brew --prefix qt 2>/dev/null)
endif

ifdef QT_PREFIX
CMAKE_PREFIX_ARG := -DCMAKE_PREFIX_PATH=$(QT_PREFIX)
endif

.PHONY: all configure build run clean

all: build

configure:
	cmake -S . -B $(BUILD_DIR) $(CMAKE_PREFIX_ARG)

build: configure
	cmake --build $(BUILD_DIR)

run: build
	./$(BUILD_DIR)/$(TARGET)

clean:
	rm -rf $(BUILD_DIR)
