CC = gcc
PG_INCLUDE = $(shell pg_config --includedir 2>/dev/null)
PG_LIB = $(shell pg_config --libdir 2>/dev/null)
CFLAGS = -Wall -Wextra -std=c11
LDFLAGS =
SERVER_SRC = Servidor(2).c

ifneq ($(PG_INCLUDE),)
CFLAGS += -I$(PG_INCLUDE)
endif

ifneq ($(PG_LIB),)
LDFLAGS += -L$(PG_LIB)
endif

.PHONY: all clean

all: cliente servidor

cliente: Cliente.c
	$(CC) $(CFLAGS) -o cliente Cliente.c

servidor: $(SERVER_SRC)
	$(CC) $(CFLAGS) -o servidor "$(SERVER_SRC)" $(LDFLAGS) -lpq

clean:
	rm -f cliente servidor
