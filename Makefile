Q ?= @
CC = arm-none-eabi-gcc
CXX = arm-none-eabi-g++
LD = arm-none-eabi-gcc
NWLINK = npx --yes -- nwlink@0.0.19

BUILD_DIR = output
APP_NAME = caelestia_os
ICON = src/icon.png

SOURCES = \
	src/main.cpp \
	src/wallpapers.cpp \
	src/wm.cpp \
	src/apps.cpp \
	src/ui.cpp

OBJECTS = $(addprefix $(BUILD_DIR)/,$(SOURCES:.cpp=.o))

# NumWorks Epsilon / EADK Compiler Flags (Cortex-M7, Zero-Heap Safe)
CPPFLAGS = -std=c++17 -Os -Wall -Wextra -g
CPPFLAGS += -mcpu=cortex-m7 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard
CPPFLAGS += -fno-exceptions -fno-rtti -fno-threadsafe-statics
CPPFLAGS += -ffunction-sections -fdata-sections
CPPFLAGS += $(shell $(NWLINK) eadk-cflags-device)

LDFLAGS = -Wl,--gc-sections -Wl,--relocatable -nostartfiles --specs=nosys.specs

.PHONY: all build clean run

all: $(BUILD_DIR)/$(APP_NAME).nwa

build: all

$(BUILD_DIR)/$(APP_NAME).nwa: $(OBJECTS) $(ICON)
	@echo "LD      $@"
	$(Q) $(NWLINK) nwa-bin $(OBJECTS) $(ICON) $@

$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@echo "CXX     $<"
	$(Q) $(CXX) $(CPPFLAGS) -c $< -o $@

run: $(BUILD_DIR)/$(APP_NAME).nwa
	$(Q) $(NWLINK) install-nwa $<

clean:
	@echo "CLEAN"
	$(Q) rm -rf $(BUILD_DIR)
