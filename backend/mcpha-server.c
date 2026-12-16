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

#pragma pack(1)
#include "fpga_config_fields.h"

volatile void *cfg;
volatile int32_t *gen;
volatile void *sts;
volatile uint32_t *hst[2];
volatile config_t* config;


int mmap_fpga(void) {
  int fd;
  if((fd = open("/dev/mem", O_RDWR)) < 0) {
    perror("open");
    return EXIT_FAILURE;
  }

  cfg = mmap(NULL, sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0x40000000);
  sts = mmap(NULL, sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0x41000000);
  gen = mmap(NULL, 16*sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0x42000000);
  hst[0] = mmap(NULL, 16*sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0x43000000);
  hst[1] = mmap(NULL, 16*sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0x44000000);

  config = (config_t*) cfg;
  close(fd);
  return 0;
}

void set_rst_value(rst_fields_t field) {
  uint32_t rst_mask = 1 << rst_offsets[field];
  config->rst = config-> rst | rst_mask;
}

void unset_rst_value(rst_fields_t field) {
  uint32_t rst_mask = 1 << rst_offsets[field];
  config->rst = config->rst & (~rst_mask);
}


void memcpy_volatile(volatile void* source, volatile void* target, size_t length) {
  for (size_t i = 0; i < length; ++i) {
    *((char*) target + i) = *((char*) source + i);
  }
}

void memset_zero_volatile(volatile void* ptr, size_t length) {
  for (size_t i = 0; i < length; ++i) {
    *((char*) ptr + i) = 0;
  }
}

void start_run_ch1() {
  unset_rst_value(rst_reset_pha_hist_ch1);
  memset_zero_volatile(hst[1], 4 * 4096);
  set_rst_value(rst_reset_pha_hist_ch1);
  unset_rst_value(rst_negator_enable_ch1); // == 5 1 0
  set_rst_value(rst_timer_run_stop_ch1); // == 10 1 1
  unset_rst_value(rst_reset_timer_ch1); // ... 
  set_rst_value(rst_reset_timer_ch1); // == 1 1 0
}

void start_run_ch0() {
  unset_rst_value(rst_reset_pha_hist_ch0);
  memset_zero_volatile(hst[0], 4 * 4096);
  set_rst_value(rst_reset_pha_hist_ch0);
  unset_rst_value(rst_negator_enable_ch0); // == 5 1 0
  set_rst_value(rst_timer_run_stop_ch0); // == 10 1 1
  unset_rst_value(rst_reset_timer_ch0); // ... 
  set_rst_value(rst_reset_timer_ch0); // == 1 1 0
}

int main(int argc, char* argv[]) {
  if (mmap_fpga()) {
    fprintf(stderr, "setup failed\n");
    perror("setup failed");
  }
  // sleep(1); // maybe it needs a sec
  volatile status_t* status = (status_t*) sts;

  if (argc < 12) {
    fprintf(stderr, "expected arguments are: config_adc_divider, config_pha_delay_ch0, config_pha_delay_ch1, config_timer_preset_ch0, config_timer_preset_ch1, config_pha_min_threshold_ch0, config_pha_min_threshold_ch1, config_pha_max_threshold_ch0, config_pha_max_threshold_ch1, start_ch0, start_ch1\n");
    fprintf(stderr, "not enough arguments provided, exiting\n");
    return 1;
  }

  config->config_adc_divider = (uint16_t) atoll(argv[1]);
  if (config->config_adc_divider < 4) unset_rst_value(rst_sample_rate_mode);
  else set_rst_value(rst_sample_rate_mode); // ... 
  config->config_pha_delay_ch0 = (uint16_t) atoll(argv[2]);
  config->config_pha_delay_ch1 = (uint16_t) atoll(argv[3]);
  config->config_timer_preset_ch0 = (uint64_t) atoll(argv[4]);
  config->config_timer_preset_ch1 = (uint64_t) atoll(argv[5]);
  config->config_pha_min_threshold_ch0 = (uint16_t) atoll(argv[6]);
  config->config_pha_min_threshold_ch1 = (uint16_t) atoll(argv[7]);
  config->config_pha_max_threshold_ch0 = (uint16_t) atoll(argv[8]);
  config->config_pha_max_threshold_ch1 = (uint16_t) atoll(argv[9]);
  bool start_ch0 = (bool) atoi(argv[10]);
  bool start_ch1 = (bool) atoi(argv[11]);

  if (start_ch0) start_run_ch0();
  if (start_ch1) start_run_ch1();

  // start_run_ch1();
  uint64_t timer_0, timer_1, timer_2, timer_3;
  while (
    (status->timer_ch0 < config->config_timer_preset_ch0) &&
    (status->timer_ch1 < config->config_timer_preset_ch1)
  );

  unset_rst_value(rst_timer_run_stop_ch0);
  unset_rst_value(rst_timer_run_stop_ch1);

  for (size_t i = 0; i < 4096; ++i) {
    printf("%u %u\n", hst[0][i], hst[1][i]);
  }

  return 0;
}
