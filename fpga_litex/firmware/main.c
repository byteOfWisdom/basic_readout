#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <stdbool.h>

#include "csr.h"

#pragma pack(1)
typedef struct {
  uint16_t test;
} config_t;


// volatile void *cfg;
// volatile config_t* config;
volatile void* io_mem;
volatile uint32_t* io_words;

int mmap_fpga(void) {
  int fd;
  if((fd = open("/dev/mem", O_RDWR)) < 0) {
    perror("open");
    return EXIT_FAILURE;
  }
  printf("pagesize is: %lu\n", sysconf(_SC_PAGESIZE));
  // cfg = mmap(NULL, sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE, MAP_SHARED, fd, ADC_OUT_ADDR);
  io_mem = mmap(NULL, 10 * sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0x40010000);
  // config = (config_t*) cfg;
  io_words = (uint32_t*) io_mem;
  close(fd);
  return 0;
}


int main(void) {
  if (mmap_fpga()) {
    fprintf(stderr, "setup failed\n");
    perror("setup failed");
  }

  // config->test = 0x2a;
  uint32_t buffer[1024];
  while (1) {
    for (size_t index = 0; index < 1024; ++index) buffer[index] = io_words[index];
    for (size_t index = 0; index < 1024; ++index) printf("at %u value is: %u\n", index, io_words[index]);
    // config->test = ~config->test;
    // printf("%u\n", config->test);
    sleep(1);
  }
  return 0;
}
