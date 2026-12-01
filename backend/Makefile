CFLAGS = -O3 -march=armv7-a -mtune=cortex-a9 -mfpu=neon -mfloat-abi=hard

all: mcpha-server

mcpha-server: mcpha-noscope.c
	CC $(CFLAGS) -o $@ $^ -lm -lpthread

clean:
	rm -f mcpha-server
