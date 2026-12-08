CC = gcc
CFLAGS = -Wall -Wextra -g
DEFINES = -D DEBUG_IMPLEMENTATION \
          -D CHUNK_IMPLEMENTATION \
          -D VALUE_IMPLEMENTATION \
		  -D VM_IMPLEMENTATION

TARGET = main
SRC = main.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(DEFINES) -o $@ $^

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all run clean