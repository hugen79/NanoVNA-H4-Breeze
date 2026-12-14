ROOT := ../..
BUILD := build
CC ?= cc
CFLAGS ?= -O2 -g
COMMON := -std=gnu11 -Wall -Wextra -Wno-unused-function -Wno-unused-const-variable -Wno-unused-variable -fno-strict-aliasing -I$(ROOT) -I$(BUILD)
.PHONY: all headless test clean
all: $(BUILD)/breeze_sim
headless: $(BUILD)/breeze_headless
$(BUILD)/shared.inc: extract.py $(ROOT)/ui.c $(ROOT)/plot.c $(ROOT)/chprintf.c
	mkdir -p $(BUILD)
	python3 extract.py $(BUILD)/shared.inc
$(BUILD)/band_shared.inc $(BUILD)/header_shared.inc: $(BUILD)/shared.inc
	test -f $@ || python3 extract.py $(BUILD)/shared.inc
DEPS := breeze_sim.c sim_rf.c sim_rf.h $(BUILD)/shared.inc $(BUILD)/band_shared.inc $(BUILD)/header_shared.inc $(ROOT)/antenna_tune.inc $(ROOT)/bands.c $(ROOT)/bands.h $(ROOT)/modes.c $(ROOT)/modes.h $(ROOT)/fonts/h4_smooth_generated.h $(ROOT)/fonts/swr_bold.h $(ROOT)/icons_marker.c
$(BUILD)/breeze_sim: $(DEPS)
	$(CC) $(CFLAGS) $(COMMON) $$(pkg-config --cflags sdl2) breeze_sim.c sim_rf.c $(ROOT)/bands.c $(ROOT)/modes.c -o $@ $$(pkg-config --libs sdl2) -lm
$(BUILD)/breeze_headless: $(DEPS)
	$(CC) $(CFLAGS) $(COMMON) -DHEADLESS breeze_sim.c sim_rf.c $(ROOT)/bands.c $(ROOT)/modes.c -o $@ -lm
$(BUILD)/test_rf: test_rf.c sim_rf.c sim_rf.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(COMMON) test_rf.c sim_rf.c -o $@ -lm
test: headless $(BUILD)/test_rf
	$(BUILD)/breeze_headless --selftest
	$(BUILD)/test_rf
clean:
	rm -rf $(BUILD)
