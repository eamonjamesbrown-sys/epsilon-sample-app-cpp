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
CPPFLAGS += $(shell nwlink nwa-cflags)

LDFLAGS = -Wl,--relocatable
LDFLAGS += -nostartfiles
LDFLAGS += --specs=nano.specs
LDFLAGS += $(shell nwlink nwa-ldflags)

ifeq ($(LINK_GC),1)
CPPFLAGS += -fdata-sections -ffunction-sections
LDFLAGS += -Wl,--gc-sections
endif

ifeq ($(LTO),1)
CPPFLAGS += -flto
LDFLAGS += -flto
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
