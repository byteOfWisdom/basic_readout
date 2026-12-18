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


volatile void *cfg;
volatile config_t* config;


int mmap_fpga(void) {
  int fd;
  if((fd = open("/dev/mem", O_RDWR)) < 0) {
    perror("open");
    return EXIT_FAILURE;
  }

  cfg = mmap(NULL, sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE, MAP_SHARED, fd, ADC_OUT_ADDR);
  config = (config_t*) cfg;
  close(fd);
  return 0;
}


int main(void) {
  if (mmap_fpga()) {
    fprintf(stderr, "setup failed\n");
    perror("setup failed");
  }

  // config->test = 0x2a;
  while (1) {
    // config->test = ~config->test;
    printf("%u\n", config->test);
    // sleep(1);
  }
  return 0;
}
