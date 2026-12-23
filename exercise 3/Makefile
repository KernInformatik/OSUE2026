include config.mk

.DEFAULT_GOAL := all
.PHONY: options all clean doc

options:
	@echo "build options:"
	@echo "CFLAGS = $(CFLAGS)"
	@echo "CC     = $(CC)"

all: $(BINARIES)

client: $(CLIENT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

server: $(SERVER_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

doc:
	doxygen Doxyfile

clean:
	rm -f *.o $(BINARIES)