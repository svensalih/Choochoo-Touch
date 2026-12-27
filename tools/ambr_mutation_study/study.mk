# Isolated study only, linked to the same host objects as the Existing study.
include ../tools/ambr_existing_study/study.mk
DIR35 := ../tools/ambr_mutation_study
.PHONY: mutation
$(BUILD_DIR)/mutation-study: $(EXISTING_OBJECTS) $(DIR35)/probe.cpp $(DIR35)/mutation.h $(EXISTING_DIR)/model.h
	@$(CXX) $(CFLAGS) $(INCLUDES) $(DIR35)/probe.cpp $(EXISTING_OBJECTS) $(LDFLAGS) -o $@
mutation: $(BUILD_DIR)/mutation-study
	@cd "$(BUILD_DIR)" && ulimit -s 65536 && ./mutation-study $(ARGS)
