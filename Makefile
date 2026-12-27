VERSION := $(shell ./get_version.sh)
CC = gcc

LIBDDV_REPO = ../libddv
LIBDDV_NAME = libddv.a
LIBDDV_PATH = libddv/$(LIBDDV_NAME)

BASE_CFLAGS = -Wall -Wextra -Wsign-conversion -Wswitch-enum -std=gnu11 \
	-Wconversion \
	-Wstrict-prototypes \
	-Wimplicit-fallthrough -DFLING_VERSION=\"$(VERSION)\" -I./libddv/include \
	-include common.h

CFLAGS = $(BASE_CFLAGS) -O3
LDFLAGS =

DEBUG_CFLAGS = $(BASE_CFLAGS) -g -fsanitize=address,undefined -fno-omit-frame-pointer
DEBUG_LDFLAGS =

ifeq ("$(DEBUG)","1")
	CFLAGS += -DDEBUG=1
	DEBUG_CFLAGS += -DDEBUG=1
endif

BIN_DIR = ./bin

FLING = $(BIN_DIR)/fling
FLING_DEBUG = $(FLING)_debug
TEST = $(BIN_DIR)/test
TEST_DEBUG = $(TEST)_debug

SRC_COMMON = sock.c parse.c file.c path.c receiver.c sender.c
SRC_FLING = main.c $(SRC_COMMON)
SRC_TEST = tests/test.c tests/test_e2e.c tests/test_file.c \
	tests/test_receiver.c tests/test_safe_path.c $(SRC_COMMON)

OBJ_FLING = $(SRC_FLING:.c=.o)
OBJ_TEST = $(SRC_TEST:.c=.o)

DEPDIR = .deps
DEPS = $(patsubst %.c,$(DEPDIR)/%.d,$(sort $(SRC_FLING) $(SRC_TEST)))
$(shell mkdir -p $(sort $(dir $(DEPS))))

DEBUG_DIR = $(DEPDIR)/debug
OBJ_FLING_DEBUG = $(addprefix $(DEBUG_DIR)/,$(OBJ_FLING))
OBJ_TEST_DEBUG = $(addprefix $(DEBUG_DIR)/,$(OBJ_TEST))
SRC_LIBDDV = $(filter-out %_sample.c,$(wildcard libddv/*.c))
OBJ_LIBDDV_DEBUG = $(addprefix $(DEBUG_DIR)/,$(SRC_LIBDDV:.c=.o))
OBJ_DEBUG = $(sort $(OBJ_FLING_DEBUG) $(OBJ_TEST_DEBUG) $(OBJ_LIBDDV_DEBUG))

.PHONY: all build-with-tests debug clean clean-objs clean-bins clean-debug clean-docs \
	test testrun testrun-slow test-data-basic test-data info check vendor vendor-back \
	libddv-build testrun-debug test-data-slow

all: $(FLING)

build-with-tests: $(FLING_DEBUG) $(TEST_DEBUG)

$(BIN_DIR):
	mkdir -p $@

$(FLING): $(OBJ_FLING) $(LIBDDV_PATH) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJ_FLING) $(LIBDDV_PATH)

$(TEST): $(OBJ_TEST) $(LIBDDV_PATH) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJ_TEST) $(LIBDDV_PATH)

debug: $(FLING_DEBUG)

$(OBJ_DEBUG) $(FLING_DEBUG) $(TEST_DEBUG): CFLAGS = $(DEBUG_CFLAGS)
$(FLING_DEBUG) $(TEST_DEBUG): LDFLAGS = $(DEBUG_LDFLAGS)
$(FLING_DEBUG): $(OBJ_FLING_DEBUG) $(OBJ_LIBDDV_DEBUG)
$(TEST_DEBUG): $(OBJ_TEST_DEBUG) $(OBJ_LIBDDV_DEBUG)
$(FLING_DEBUG) $(TEST_DEBUG): | $(BIN_DIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

$(filter $(DEBUG_DIR)/tests/%,$(OBJ_TEST_DEBUG)): TEST_CPPFLAGS = -DTEST_FLING_BIN='"$(FLING_DEBUG)"'

$(DEBUG_DIR)/%.o: %.c Makefile
	mkdir -p $(@D)
	$(CC) $(CFLAGS) $(TEST_CPPFLAGS) -MMD -MP -MF $(@:.o=.d) -c -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -MMD -MP -MF $(DEPDIR)/$*.d -c -o $@ $<

-include $(DEPS) $(OBJ_DEBUG:.o=.d)

test: $(FLING) $(TEST)

testrun: test
	$(TEST)

testrun-debug: build-with-tests
	$(TEST_DEBUG)

testrun-slow: test
	$(TEST) s

test-data-basic:
	mkdir -p tests/data tests/gen-data
	@if command -v tmutil >/dev/null 2>&1 && \
		destinations=$$(LC_ALL=C tmutil destinationinfo 2>/dev/null) && \
		printf '%s\n' "$$destinations" | grep -q '^ID[[:space:]]*:'; then \
		tmutil addexclusion tests/data tests/gen-data; \
	fi
	# empty file
	touch tests/gen-data/file-0.dat
	# long file name
	touch "tests/gen-data/$(shell printf 'a%.0s' $$(seq 1 255))"
	dd if=/dev/zero of=tests/gen-data/file-1k.dat bs=1K count=1 status=none
	dd if=/dev/zero of=tests/gen-data/file-1M.dat bs=1M count=1 status=none
	dd if=/dev/zero of=tests/gen-data/file-10M.dat bs=10M count=1 status=none
	cp tests/gen-data/file-10M.dat tests/gen-data/conc1.dat
	cp tests/gen-data/file-10M.dat tests/gen-data/conc2.dat
	cp tests/gen-data/file-10M.dat tests/gen-data/conc3.dat
	mkdir -p tests/gen-data/dir1/dir2
	mkdir -p tests/gen-data/dir1/dir3/dir4
	touch tests/gen-data/dir1/dir2/file2 tests/gen-data/dir1/dir3/dir4/file4 \
		tests/gen-data/dir1/dir3/file3 tests/gen-data/dir1/file1
	cp tests/gen-data/file-1k.dat tests/gen-data/dir1/dir2/

test-data-slow: test-data-basic
	dd if=/dev/zero of=tests/gen-data/file-100M.dat bs=100M count=1 status=none
	dd if=/dev/zero of=tests/gen-data/file-1G.dat bs=1G count=1 status=none
	dd if=/dev/zero of=tests/gen-data/file-5G.dat bs=1G count=5 status=none
	dd if=/dev/zero of=tests/gen-data/file-10G.dat bs=1G count=10 status=none

test-data: test-data-slow

check:
	cppcheck --enable=all \
		--suppress=missingIncludeSystem \
		--check-level=exhaustive \
		-ilibddv/ \
		--suppress='*:libddv/*' \
		--suppress='*:playground.c' \
		--suppress=constParameterCallback \
		--suppress=checkersReport \
		--suppress=variableScope \
		.

clean: clean-objs clean-bins clean-docs

clean-objs:
	rm -f $(OBJ_FLING) $(OBJ_TEST)
	rm -rf $(DEPDIR)/*
	$(MAKE) -C libddv clean

clean-bins:
	rm -f $(FLING) $(FLING_DEBUG) $(TEST) $(TEST_DEBUG)

clean-debug:
	rm -f $(FLING_DEBUG) $(TEST_DEBUG)

clean-docs:
	rm -rf docs

vendor:
	@echo "Vendoring libddv..."
	rm -rf libddv
	git clone --no-local --depth 1 $(LIBDDV_REPO) libddv
	rm -rf libddv/.git
	rm -f libddv/.gitignore
	@echo "Done. Don't forget to commit the changes."

vendor-back:
	@test -d "$(LIBDDV_REPO)/.git"
	rsync -a --checksum --delete \
		--exclude='.git' --exclude='/.gitignore' \
		--exclude='bin/' --exclude='a.out' --exclude='*.o' --exclude='*.a' \
		libddv/ "$(LIBDDV_REPO)/"

$(LIBDDV_PATH): libddv-build
	$(MAKE) -C libddv $(LIBDDV_NAME)

info:
	@echo "Source files (common): $(SRC_COMMON)"
	@echo "Source files (fling): $(SRC_FLING)"
	@echo "Source files (test): $(SRC_TEST)"
	@echo "Object files (fling): $(OBJ_FLING)"
	@echo "Object files (test): $(OBJ_TEST)"
	@echo "Dependencies: $(DEPS)"
