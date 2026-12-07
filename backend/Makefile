CFLAGS = -O2 -march=armv7-a -mtune=cortex-a9 -mfpu=neon -mfloat-abi=hard
DBGFLAGS = -O2 -Wall -Wextra -Wpedantic

all: mcpha-server

test:
	gcc $(DBGFLAGS) -o tmp/mcpha-server-test mcpha-server.c

mcpha-server: mcpha-noscope.c
	gcc $(CFLAGS) -o $@ $^ -lm -lpthread

clean:
	rm -f mcpha-server
