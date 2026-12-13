EADK_INC = $(dir $(shell find /usr/local/lib/node_modules/nwlink -name "eadk.h" | head -n 1))
LINK_GC = 1
LTO = 1

define object_for
$(addprefix $(BUILD_DIR)/,$(addsuffix .o,$(basename $(1))))
endef

src = $(addprefix src/,\
  main.cpp \
)

CPPFLAGS = -std=c++11 -fno-exceptions
CPPFLAGS += -Os -Wall
CPPFLAGS += -I$(EADK_INC)

LDFLAGS = -Wl,--relocatable
LDFLAGS += -nostartfiles
LDFLAGS += --specs=nano.specs

ifeq ($(LINK_GC),1)
CPPFLAGS += -fdata-sections -ffunction-sections
LDFLAGS += -Wl,-e,main -Wl,-u,eadk_app_name -Wl,-u,eadk_app_icon -Wl,-u,eadk_api_level
LDFLAGS += -Wl,--gc-sections
endif

ifeq ($(LTO),1)
CPPFLAGS += -flto -fno-fat-lto-objects
CPPFLAGS += -fwhole-program
CPPFLAGS += -fvisibility=internal
LDFLAGS += -flinker-output=nolto-rel
endif

BUILD_DIR = target
objs = $(call object_for,$(src)) $(BUILD_DIR)/src/icon.o
HEADERS = $(wildcard src/*.h)

all: $(BUILD_DIR)/caelestia.nwa

$(BUILD_DIR)/%.nwa: $(objs)
	@echo "LD      $@"
	$(Q) arm-none-eabi-gcc $(CPPFLAGS) $(LDFLAGS) $^ -lm -o $@

$(BUILD_DIR)/%.o: %.cpp $(HEADERS)
	@mkdir -p $(@D)
	@echo "CXX     $<"
	$(Q) arm-none-eabi-g++ $(CPPFLAGS) -c $< -o $@

$(BUILD_DIR)/src/icon.o: src/icon.png
	@mkdir -p $(@D)
	@echo "ICON    $<"
	$(Q) nwlink png-icon-o $< $@

.PHONY: build
build: $(BUILD_DIR)/caelestia.nwa

.PHONY: clean
clean:
	@echo "CLEAN"
	$(Q) rm -rf $(BUILD_DIR)
