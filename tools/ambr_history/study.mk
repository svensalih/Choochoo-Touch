# Linux feasibility probe. Reuse the production render objects and test fixtures.
include ../tools/ambr_stability/audit.mk
STUDY_DIR := ../tools/ambr_history
.PHONY: history-objects history-study
history-objects: $(AUDIT_OBJECTS)
history-study: $(BUILD_DIR)/history-study
$(BUILD_DIR)/history-study: $(AUDIT_OBJECTS) $(STUDY_DIR)/probe.cpp $(STUDY_DIR)/study.mk $(AUDIT_DIR)/probe.cpp $(AUDIT_DIR)/preview25_check.inc
	@$(CXX) $(CFLAGS) $(INCLUDES) $(STUDY_DIR)/probe.cpp $(AUDIT_OBJECTS) -o $@ $(LDFLAGS) -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free
