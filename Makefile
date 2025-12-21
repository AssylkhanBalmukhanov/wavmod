CC = gcc
CFLAGS = -Wall -Wextra -std=c90 -g -MMD -MP
SRC_DIR = src
OBJ_DIR = obj
TARGET = wavmod

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))
DEPS = $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

test: $(TARGET)
	@chmod +x tests/run_test.sh
	@./tests/run_test.sh

-include $(DEPS)
.PHONY: all clean test