CFLAGS = -O2 -march=armv7-a -mtune=cortex-a9 -mfpu=neon -mfloat-abi=hard
DBGFLAGS = -std=c23 -O2 -Wall -Wextra -Wpedantic

all: mcpha-server

test:
	gcc $(DBGFLAGS) -o tmp/mcpha-server-test mcpha-server.c

mcpha-server: mcpha-server.c
	gcc $(CFLAGS) -o $@ $^ -lm -lpthread

clean:
	rm -f mcpha-server
