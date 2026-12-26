# Standalone offline probe built against the same objects as Makefile.test.
EXISTING_DIR := ../tools/ambr_existing_study
EXISTING_OBJECTS := $(foreach s,$(filter-out src/pattern_clone_utils.cpp,$(COMMON_SOURCES)) $(MOCK_SOURCES),$(call object_for,$(s)))
.PHONY: existing
$(BUILD_DIR)/existing-study: $(EXISTING_OBJECTS) $(EXISTING_DIR)/probe.cpp $(EXISTING_DIR)/model.h
	@$(CXX) $(CFLAGS) $(INCLUDES) $(EXISTING_DIR)/probe.cpp $(EXISTING_OBJECTS) $(LDFLAGS) -o $@
existing: $(BUILD_DIR)/existing-study
	@cd "$(BUILD_DIR)" && ulimit -s 65536 && ./existing-study $(ARGS)
