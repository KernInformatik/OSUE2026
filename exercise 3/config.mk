# compiler
CC := gcc

# flags
COMMON_FLAGS := -std=c99 -pedantic -Wall -Wextra -O2 -g \
	-D_DEFAULT_SOURCE -D_BSD_SOURCE -D_SVID_SOURCE \
	-D_POSIX_C_SOURCE=200809L

ASAN := -fsanitize=address -fsanitize=undefined -fno-omit-frame-pointer -fno-common
CFLAGS := $(COMMON_FLAGS) $(ASAN)

# object files
CLIENT_OBJ := client.o
SERVER_OBJ := server.o

# executables
BINARIES := client server