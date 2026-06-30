BUILD_DIR := build

.PHONY: all clean flash

all: $(BUILD_DIR)/vera_pico.uf2

$(BUILD_DIR)/vera_pico.uf2: $(BUILD_DIR)/Makefile main.c CMakeLists.txt
	$(MAKE) -C $(BUILD_DIR) -j$(shell nproc 2>/dev/null || sysctl -n hw.logicalcpu)

$(BUILD_DIR)/Makefile:
	mkdir -p $(BUILD_DIR)
	cd $(BUILD_DIR) && cmake .. -DPICO_BOARD=pico2

clean:
	rm -rf $(BUILD_DIR)

flash: all
	cp $(BUILD_DIR)/vera_pico.uf2 /Volumes/RP2350
