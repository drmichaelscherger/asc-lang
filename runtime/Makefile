CC = clang
CLANG ?= clang
PYTHON ?= python3
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic
BUILD := build
LIB := $(BUILD)/libasc_cpu.a
HEADER := include/asc_runtime.h

.PHONY: all test frontend-test conformance clean
all: $(LIB)

$(BUILD):
	mkdir -p $@

$(BUILD)/asc_runtime.o: cpu/asc_runtime.c $(HEADER) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude -c $< -o $@

$(LIB): $(BUILD)/asc_runtime.o
	$(AR) rcs $@ $<

$(BUILD)/cpu_context: tests/cpu_context.c $(HEADER) $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $< $(LIB) $(LDFLAGS) -o $@

$(BUILD)/cpu_partial_mask: tests/cpu_partial_mask.c cpu/asc_runtime.c $(HEADER) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $< $(LDFLAGS) -o $@

$(BUILD)/cpu_runtime_demo: tests/cpu_runtime_demo.ll $(LIB)
	$(CLANG) -Wno-override-module $< $(LIB) $(LDFLAGS) -o $@

$(BUILD)/cpu_numeric: tests/cpu_numeric.c $(HEADER) $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Iinclude $< $(LIB) $(LDFLAGS) -o $@

test: $(BUILD)/cpu_context $(BUILD)/cpu_partial_mask $(BUILD)/cpu_runtime_demo $(BUILD)/cpu_numeric
	$(BUILD)/cpu_context
	$(BUILD)/cpu_partial_mask
	$(BUILD)/cpu_runtime_demo
	$(BUILD)/cpu_numeric
	@set -e; for case in divide remainder real-divide empty nth nth-real non-ascii stale; do \
		status=0; $(BUILD)/cpu_numeric "$$case" 2> "$(BUILD)/$$case.stderr" || status=$$?; \
		test "$$status" -eq 1 && grep -q '^ASC runtime error: ' "$(BUILD)/$$case.stderr" || exit 1; \
	done
	@set -e; for expected in tests/*.stdout; do \
		source=$${expected%.stdout}; name=$${source##*/}; \
		$(PYTHON) ../compiler/ascc.py --target=cpu -o "$(BUILD)/$$name.ll" --exe "$(BUILD)/$$name" "$$source.asc"; \
		"$(BUILD)/$$name" > "$(BUILD)/$$name.stdout"; \
		diff -u "$$expected" "$(BUILD)/$$name.stdout"; \
	done
	@set -e; for expected in tests/*.stderr; do \
		source=$${expected%.stderr}; name=$${source##*/}; \
		$(PYTHON) ../compiler/ascc.py --target=cpu -o "$(BUILD)/$$name.ll" --exe "$(BUILD)/$$name" "$$source.asc"; \
		status=0; "$(BUILD)/$$name" > "$(BUILD)/$$name.stdout" 2> "$(BUILD)/$$name.stderr" || status=$$?; \
		test "$$status" -eq 1 && test ! -s "$(BUILD)/$$name.stdout" || exit 1; \
		diff -u "$$expected" "$(BUILD)/$$name.stderr"; \
	done

frontend-test:
	$(PYTHON) ../tests/run_conformance.py --frontend-only

conformance:
	$(PYTHON) ../tests/run_conformance.py

clean:
	$(RM) -r -- "$(BUILD)"
