# Isolated comparison using the Preview 35 host engine.
include ../tools/ambr_existing_study/study.mk
DIR36 := ../tools/ambr_scale_study
.PHONY: scale-study
$(BUILD_DIR)/scale-study: $(EXISTING_OBJECTS) $(DIR36)/probe.cpp $(DIR36)/model.h
	@$(CXX) $(CFLAGS) $(INCLUDES) $(DIR36)/probe.cpp $(EXISTING_OBJECTS) $(LDFLAGS) -o $@
scale-study: $(BUILD_DIR)/scale-study
	@cd "$(BUILD_DIR)" && ulimit -s 65536 && ./scale-study $(ARGS)
