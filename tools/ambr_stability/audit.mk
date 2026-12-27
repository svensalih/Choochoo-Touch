# Linux host only. Reuse the repository's engine objects and mocked platform.
include Makefile.test
AUDIT_OBJECTS := $(filter-out $(call object_for,tests/render_engine_measurements.cpp),$(MEASURE_OBJECTS))
AUDIT_DIR := ../tools/ambr_stability
.PHONY: audit
audit: $(BUILD_DIR)/audit
$(BUILD_DIR)/audit: $(AUDIT_OBJECTS) $(AUDIT_DIR)/probe.cpp $(AUDIT_DIR)/preview25_check.inc $(AUDIT_DIR)/preview31_check.inc $(AUDIT_DIR)/preview38_check.inc src/touch_step_editor.inc src/touch_step_editor.h src/touch_grid.inc $(AUDIT_DIR)/velocity_check.inc $(AUDIT_DIR)/audit.mk
	@$(CXX) $(CFLAGS) $(INCLUDES) $(AUDIT_DIR)/probe.cpp $(AUDIT_OBJECTS) -o $@ $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free

# Separate diagnostic binary. Run it in a temporary directory.
.PHONY: review36
review36: $(BUILD_DIR)/review36
$(BUILD_DIR)/review36: $(AUDIT_OBJECTS) $(AUDIT_DIR)/review36.cpp $(AUDIT_DIR)/audit.mk
	@$(CXX) $(CFLAGS) $(INCLUDES) $(AUDIT_DIR)/review36.cpp $(AUDIT_OBJECTS) -o $@ $(LDFLAGS)
