# Invoke from the project root after building the host tests.
include Makefile.test
.PHONY: drift-probe
drift-probe: $(OBJECTS)
	@set -eu; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	$(CXX) $(CFLAGS) $(INCLUDES) -c ../tools/ambr_drift/probe.cpp -o "$$tmp/probe.o"; \
	$(CXX) "$$tmp/probe.o" $(OBJECTS) $(LDFLAGS) -o "$$tmp/probe"; \
	ulimit -s 65536; "$$tmp/probe" -tc="Drift study*"
