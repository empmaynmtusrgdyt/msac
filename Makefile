CXX	:= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -I. -MMD -MP
TARGET := msac.out
BUILD_DIR := build

SRCS := $(shell find src -name '*.cpp')
OBJS := $(SRCS:src/%.cpp=$(BUILD_DIR)/%.o)
DEPS := $(OBJS:.o=.d)

.PHONY: all clean rebuild test-s test-a

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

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

-include $(DEPS)

rebuild: clean all

clean:
	rm -rf $(BUILD_DIR) $(TARGET)