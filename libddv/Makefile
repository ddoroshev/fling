CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 \
	-Wconversion -Wnull-dereference -Wstrict-prototypes \
	-I./include -include $(CURDIR)/include/ddv_types.h \
	-O2 -g

ifdef ASAN
CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer
endif

AR = ar
ARFLAGS = rcs

LIB = libddv.a

SRC = $(filter-out %_sample.c, $(wildcard *.c))
OBJ = $(SRC:.c=.o)

SAMPLES_SRC = $(wildcard *_sample.c)
SAMPLES_BIN = $(patsubst %.c, bin/%, $(SAMPLES_SRC))

.PHONY: all
all: $(LIB) $(SAMPLES_BIN)

$(LIB): $(OBJ)
	$(AR) $(ARFLAGS) $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

bin:
	mkdir -p bin

bin/%: %.c $(LIB) | bin
	$(CC) $(CFLAGS) $< -L. -lddv -o $@

.PHONY: asan
asan:
	$(MAKE) clean
	$(MAKE) ASAN=1

.PHONY: clean
clean:
	rm -rf *.o *.a *.dSYM bin
