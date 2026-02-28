# --- Compiler and Flags ---
CC = gcc
CFLAGS_DEBUG   = -ansi -pedantic-errors -Wall -Wextra -g -fPIC
CFLAGS_RELEASE = -ansi -pedantic-errors -Wall -Wextra -DNDEBUG -O3 -fPIC
LDFLAGS = -lpthread

# --- Build Mode (default: debug) ---
BUILD ?= debug
ifeq ($(BUILD),debug)
  CFLAGS = $(CFLAGS_DEBUG)
else ifeq ($(BUILD),release)
  CFLAGS = $(CFLAGS_RELEASE)
endif

# --- Directories ---
SRC_DIR   = ../src
INC_DIR   = ../inc
TEST_DIR  = ../test
BIN_DIR   = ../bin/$(BUILD)
DS_DIR    = ../../ds/src
SCHED_DIR = ../../projects/sched/src
SCHED_INC = ../../projects/sched/inc

# --- Includes ---
CFLAGS += -I$(INC_DIR) -I$(SCHED_INC) -I../../ds/inc

# --- Objects ---
WD_OBJS    = $(SRC_DIR)/wd_client.o $(SRC_DIR)/wd.o $(SRC_DIR)/wd_lib.o
DS_OBJS    = $(DS_DIR)/pq.o $(DS_DIR)/sortedl.o $(DS_DIR)/dll.o $(DS_DIR)/uid.o

LIBWD     = libwd.a
LIBSCHED  = libsched.so

# --- Targets ---
all: $(BIN_DIR)/wd $(BIN_DIR)/wd_test

# Watchdog process executable
$(BIN_DIR)/wd: $(SRC_DIR)/wd.o $(LIBWD) $(DS_OBJS) $(BIN_DIR)/$(LIBSCHED) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(SRC_DIR)/wd.o $(LIBWD) $(DS_OBJS) -L$(BIN_DIR) -lsched -Wl,-rpath=\$$ORIGIN $(LDFLAGS)

# Test executable
$(BIN_DIR)/wd_test: $(TEST_DIR)/wd_test.o $(LIBWD) $(DS_OBJS) $(BIN_DIR)/$(LIBSCHED) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $(TEST_DIR)/wd_test.o $(LIBWD) $(DS_OBJS) -L$(BIN_DIR) -lsched -Wl,-rpath=\$$ORIGIN $(LDFLAGS)

# Static library (for WD)
$(LIBWD): $(WD_OBJS)
	ar rcs $@ $^

# Dynamic library (sched) built into BIN_DIR
$(BIN_DIR)/$(LIBSCHED): $(SCHED_DIR)/task.o $(SCHED_DIR)/sched.o | $(BIN_DIR)
	$(CC) -shared -o $@ $^

# --- Compilation rules ---
$(SRC_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_DIR)/%.o: $(TEST_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(SCHED_DIR)/%.o: $(SCHED_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(DS_DIR)/%.o: $(DS_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# --- Ensure bin directory exists ---
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

debug:
	$(MAKE) -f wd.mak BUILD=debug
release:
	$(MAKE) -f wd.mak BUILD=release

# --- Clean ---
clean:
	rm -f $(SRC_DIR)/*.o $(TEST_DIR)/*.o $(SCHED_DIR)/*.o $(DS_DIR)/*.o $(LIBWD) $(BIN_DIR)/$(LIBSCHED) \
	      ../bin/debug/* ../bin/release/*
