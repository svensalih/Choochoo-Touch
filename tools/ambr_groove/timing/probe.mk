# Optional, standalone Linux study. Use after tracker/Makefile.test.
CFLAGS = -std=c++17 -Wall -O1 -g0 -DTEST -DTEST_PORTMASTER_INPUT
TIMING_SRC = ../tools/ambr_groove/timing
TIMING_LIB = $(filter-out $(BUILD_DIR)/obj/tests/render_engine_measurements.o,$(MEASURE_OBJECTS))
.PHONY: timing-libs timing-probe
timing-libs: $(TIMING_LIB)
timing-probe: $(BUILD_DIR)/timing-probe
$(BUILD_DIR)/timing-probe: $(TIMING_SRC)/probe.cpp $(TIMING_LIB)
	$(CXX) $(CFLAGS) $(INCLUDES) $< $(TIMING_LIB) $(LDFLAGS) -o $@
