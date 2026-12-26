# Use in tracker/ with Makefile.test. No changes to application or test targets.
STUDY_DIR := ../tools/ambr_fill_study
STUDY_OBJECTS := $(foreach s,$(filter-out src/pattern_clone_utils.cpp,$(COMMON_SOURCES)) $(MOCK_SOURCES),$(call object_for,$(s)))
.PHONY: study-deps study
study-deps: $(STUDY_OBJECTS)
$(BUILD_DIR)/fill-study: $(STUDY_OBJECTS) $(STUDY_DIR)/probe.cpp $(STUDY_DIR)/model.h
	@$(CXX) $(CFLAGS) $(INCLUDES) $(STUDY_DIR)/probe.cpp $(STUDY_OBJECTS) $(LDFLAGS) -o $@
study: $(BUILD_DIR)/fill-study
	@cd "$(BUILD_DIR)" && ulimit -s 65536 && ./fill-study $(ARGS)
