CC = gcc
CFLAGS = -Wall -Wextra -g -O0

DEFINES = -D CHUNK_IMPLEMENTATION \
          -D VALUE_IMPLEMENTATION \
          -D VM_IMPLEMENTATION \
          -D COMPILER_IMPLEMENTATION \
          -D SCANNER_IMPLEMENTATION \
          -D HASH_TABLE_IMPLEMENTATION

ifeq ($(DEBUG),1)
    DEFINES += -D DEBUG_IMPLEMENTATION
endif

TARGET = main
SRC = main.c

.PHONY: all run clean FORCE

all: $(TARGET)

$(TARGET): $(SRC) FORCE
	$(CC) $(CFLAGS) $(DEFINES) -o $@ $(SRC)

FORCE:

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)