# Makefile para Sandbox SIOP
# Uso:
#   make            -> compila ./sandbox
#   make demos      -> compila los programas de prueba de source/setrlimit
#   make clean      -> borra los generados

CC      ?= cc
CFLAGS  ?= -O2 -g -std=c11
CFLAGS  += -Wall -Wextra -Wpedantic

# Necesarios para este proyecto (ptrace, seccomp, chroot, etc.).
REQUIRED_CPPFLAGS := -D_GNU_SOURCE -Isource
REQUIRED_LDLIBS   := -lseccomp -laudit

SRC_DIR   := source
BUILD_DIR := build
TARGET    := sandbox

# Todos los .c salvo los main independientes de source/setrlimit.
SRCS := $(filter-out \
	$(SRC_DIR)/setrlimit/main.c \
	$(SRC_DIR)/setrlimit/programa.c, \
	$(sort $(shell find $(SRC_DIR) -name '*.c')))
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

# Demos aisladas (se ejecutan desde build/, porque usan ./programa).
DEMO_SRCS := $(SRC_DIR)/setrlimit/main.c $(SRC_DIR)/setrlimit/programa.c
DEMO_OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(DEMO_SRCS))
DEMO_TARGETS := $(BUILD_DIR)/setrlimit-demo $(BUILD_DIR)/programa

JOCS_DIR  := jocs_prova
JOCS_SRCS := $(filter-out $(JOCS_DIR)/connexio.c, $(wildcard $(JOCS_DIR)/*.c))
JOCS_BINS := $(JOCS_SRCS:.c=.static)

.PHONY: all demos clean run jocs-static

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS) $(REQUIRED_LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(REQUIRED_CPPFLAGS) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/setrlimit-demo: $(BUILD_DIR)/setrlimit/main.o $(BUILD_DIR)/setrlimit/limit_recursos.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/programa: $(BUILD_DIR)/setrlimit/programa.o
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

demos: $(DEMO_TARGETS)

$(JOCS_DIR)/%.static: $(JOCS_DIR)/%.c
	$(CC) $(CFLAGS) -static $< -o $@

jocs-static: $(JOCS_BINS)

run: $(TARGET)
	./$(TARGET) $(ARGS)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

-include $(DEPS)
