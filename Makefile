CC = gcc
CFLAGS = -Wall -Wextra -O2

billmanager: main.c
	$(CC) $(CFLAGS) -o billmanager main.c

clean:
	rm -f billmanager billmanager.exe
