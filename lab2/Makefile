CC = gcc
CFLAGS = -Wall -Wextra

SRC = download.c utils.c getip.c clientTCP.c ftp.c
HEADERS = utils.h getip.h clientTCP.h ftp.h

download: $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o download

clean:
	rm -f download

.PHONY: clean