# Independent of the shipped targets. Reuse the engine objects from the timing study.
include ../tools/ambr_groove/timing/probe.mk
.PHONY: human-probe
human-probe: $(BUILD_DIR)/human-probe
$(BUILD_DIR)/human-probe: ../tools/ambr_groove/human/probe.cpp $(TIMING_LIB)
	$(CXX) $(CFLAGS) $(INCLUDES) $< $(TIMING_LIB) $(LDFLAGS) -o $@
