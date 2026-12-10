CXX	:= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -I. -MMD -MP
TARGET := msac.out
BUILD_DIR := build

GEN_TARGET := $(BUILD_DIR)/ssh_gen.out
GEN_SRCS := gen/ssh_log_gen.cpp gen/main.cpp

DOCS_DIR := docs
REPORT_FILE := $(DOCS_DIR)/ssh_results.txt
SEED_COUNTS := 1000 5000 10000 50000 100000 500000 1000000

SRCS := $(shell find src -name '*.cpp')
OBJS := $(SRCS:src/%.cpp=$(BUILD_DIR)/%.o)
DEPS := $(OBJS:.o=.d)

BENCH_SCRIPT := scripts/benchmark.py
PYTHON := $(if $(wildcard /opt/homebrew/bin/python3),/opt/homebrew/bin/python3,python3)

.PHONY: all clean rebuild test-s test-a test-seed gen benchmark

all: $(TARGET)

gen: $(GEN_TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

$(GEN_TARGET): $(GEN_SRCS) include/ssh_log_gen.hpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -I. $(GEN_SRCS) -o $@

test-s: all
	@mkdir -p $(BUILD_DIR)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -I. \
			tests/static_model_with_encoder_and_decoder_test.cpp \
			$(filter-out $(BUILD_DIR)/cli/main.o,$(OBJS)) \
			-o $(BUILD_DIR)/test_static
	./$(BUILD_DIR)/test_static

test-a: all
	@mkdir -p $(BUILD_DIR)
	$(CXX) -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -I. \
			tests/adaptive_model_with_encoder_and_decoder_test.cpp \
			$(filter-out $(BUILD_DIR)/cli/main.o,$(OBJS)) \
			-o $(BUILD_DIR)/test_adaptive
	./$(BUILD_DIR)/test_adaptive

test-seed: all $(GEN_TARGET)
	@mkdir -p $(BUILD_DIR) $(DOCS_DIR)
	: > $(REPORT_FILE)
	@set -e; { \
		echo "SSH log compression benchmark report"; \
		echo "Date: $$(date '+%Y-%m-%d %H:%M:%S')"; \
		echo "Line counts: $(SEED_COUNTS)"; \
		echo ""; \
		for n in $(SEED_COUNTS); do \
			echo "=========================================="; \
			echo "Lines: $$n"; \
			echo "=========================================="; \
			./$(GEN_TARGET) $$n; \
			mv ssh_gen.log $(BUILD_DIR)/ssh_$$n.log; \
			echo "[static model]"; \
			./$(TARGET) -se $(BUILD_DIR)/ssh_$$n.log $(BUILD_DIR)/ssh_$$n.static.bin; \
			./$(TARGET) -sd $(BUILD_DIR)/ssh_$$n.static.bin $(BUILD_DIR)/ssh_$$n.static.dec.log; \
			if cmp -s $(BUILD_DIR)/ssh_$$n.log $(BUILD_DIR)/ssh_$$n.static.dec.log; then \
				echo "verify static: OK"; \
			else \
				echo "verify static: FAIL"; \
				exit 1; \
			fi; \
			echo "[adaptive model]"; \
			./$(TARGET) -ae $(BUILD_DIR)/ssh_$$n.log $(BUILD_DIR)/ssh_$$n.adapt.bin; \
			./$(TARGET) -ad $(BUILD_DIR)/ssh_$$n.adapt.bin $(BUILD_DIR)/ssh_$$n.adapt.dec.log; \
			if cmp -s $(BUILD_DIR)/ssh_$$n.log $(BUILD_DIR)/ssh_$$n.adapt.dec.log; then \
				echo "verify adaptive: OK"; \
			else \
				echo "verify adaptive: FAIL"; \
				exit 1; \
			fi; \
			echo ""; \
		done; \
	} | tee $(REPORT_FILE)

benchmark: all $(GEN_TARGET)
	$(PYTHON) $(BENCH_SCRIPT)

-include $(DEPS)

rebuild: clean all

clean:
	rm -rf $(BUILD_DIR) $(TARGET) ssh_gen.log ssh_gen.bin ssh_gen2.log