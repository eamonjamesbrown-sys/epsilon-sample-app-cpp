BUILD_DIR = target
APP = $(BUILD_DIR)/caelestia

CPPFLAGS = -std=c++11 -fno-exceptions -Os -Wall
CPPFLAGS += -fdata-sections -ffunction-sections -flto -fno-fat-lto-objects
CPPFLAGS += $(shell nwlink eadk-cflags-device)

LDFLAGS = -Wl,--relocatable -nostartfiles --specs=nano.specs --specs=nosys.specs
LDFLAGS += -Wl,-e,main -Wl,-u,eadk_app_name -Wl,-u,eadk_app_icon -Wl,-u,eadk_api_level
LDFLAGS += -Wl,--gc-sections -flinker-output=nolto-rel

all: $(APP).bin $(APP).nwa

$(APP).bin: $(APP).nwa
	nwlink nwa-bin $< $@

$(APP).nwa: $(BUILD_DIR)/main.o $(BUILD_DIR)/icon.o
	arm-none-eabi-gcc $(CPPFLAGS) $(LDFLAGS) $^ -lm -o $@

$(BUILD_DIR)/main.o: src/main.cpp
	@mkdir -p $(@D)
	arm-none-eabi-g++ $(CPPFLAGS) -c $< -o $@

$(BUILD_DIR)/icon.o: src/icon.png
	@mkdir -p $(@D)
	nwlink png-icon-o $< $@

.PHONY: build clean
build: all
clean:
	rm -rf $(BUILD_DIR)
