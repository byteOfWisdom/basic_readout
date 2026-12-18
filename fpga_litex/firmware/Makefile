CFLAGS = -O2 -march=armv7-a -mtune=cortex-a9 -mfpu=neon -mfloat-abi=hard
DBGFLAGS = -std=c23 -O2 -Wall -Wextra -Wpedantic

all: test

test:
	gcc $(DBGFLAGS) -o ../build/firmware main.c

run: build
	./main

build: main.c
	gcc $(CFLAGS) -o $@ $^ -lm -lpthread

clean:
	rm -f main
