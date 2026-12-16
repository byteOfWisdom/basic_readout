CFLAGS = -O2 -march=armv7-a -mtune=cortex-a9 -mfpu=neon -mfloat-abi=hard
DBGFLAGS = -std=c23 -O2 -Wall -Wextra -Wpedantic
REMOTE = root@131.220.221.6

all: mcpha-server

test:
	gcc $(DBGFLAGS) -o tmp/mcpha-server-test mcpha-server.c

run: build
	make run_only


run_only:
	ssh $(REMOTE) 'cd ~/testing/ && ./mcpha-server'

build:
	scp ./mcpha-server.c $(REMOTE):~/testing/
	scp ./fpga_config_fields.h $(REMOTE):~/testing/
	scp ./Makefile $(REMOTE):~/testing/
	ssh $(REMOTE) 'cd ~/testing/ && make'

mcpha-server: mcpha-server.c
	gcc $(CFLAGS) -o $@ $^ -lm -lpthread

clean:
	rm -f mcpha-server
