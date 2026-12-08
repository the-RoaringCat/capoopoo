CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D SCANNER_IMPLEMENTATION -D PARSER_IMPLEMENTATION

main: main.c
	$(CC) $(CFLAGS) main.c -o main

run: main
	./main

clean:
	rm -f main