CC = gcc
COMMON_FLAGS := -std=c99 -pedantic -Wall -lm -O2 \
	-D_DEFAULT_SOURCE -D_BSD_SOURCE -D_SVID_SOURCE \
	-D_POSIX_C_SOURCE=200809L -g

ASAN := -fsanitize=address -fsanitize=undefined -fno-omit-frame-pointer -fno-common
CFLAGS := $(COMMON_FLAGS) $(ASAN)

.PHONY: options all clean doc
options:
	@echo "build options:"
	@echo "CFLAGS = $(CFLAGS)"
	@echo "CC     = $(CC)"

all: main

%.o:%.c
	$(CC) $(CFLAGS)  -c $< -o $@

clean:
	rm -rf *.o main