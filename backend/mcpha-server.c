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

#include "fpga_config_fields.h"

volatile void *cfg;
volatile int32_t *gen;
volatile void *sts;
volatile uint32_t *hst[2];

// int setup_fpga(void);

int setup_fpga(void) {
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

  close(fd);
  return 0;
}

void set_config_value(config_fields_t field, uint64_t value) {
  size_t mem_width = config_widths[field];
  size_t byte_offset = config_offsets[field] / 8;
  volatile void* start_addr = (void*) ((char*) cfg + byte_offset);
  if (mem_width == 16) *(uint16_t *) start_addr = (uint16_t) value;
  else if (mem_width == 32) *(uint32_t *) start_addr = (uint32_t) value;
  else if (mem_width == 64) *(uint64_t *) start_addr = (uint64_t) value;
  else {fprintf(stderr, "something went really wrong for field %d with mem_width of %lu\n", field, mem_width);}
}


void set_rst_value(rst_fields_t field, bool value) {
  uint32_t rst_mask = 1 >> rst_offsets[field];
  if (value) {
    *(uint32_t*) cfg |= rst_mask;
  } else {
    rst_mask = ~rst_mask;
    *(uint32_t*) cfg &= rst_mask;
  }
}

void read_status(status_fields_t field, void* to) {
  size_t mem_width = sts_widths[field];
  size_t offset = sts_offsets[field] / 8;
  if (mem_width == 16) *(uint16_t*) to = *(uint16_t*) (((char*) sts) + offset);
  if (mem_width == 32) *(uint32_t*) to = *(uint32_t*) ((char*) sts + offset);
  if (mem_width == 64) *(uint64_t*) to = *(uint64_t*) ((char*) sts + offset);
}


void write_zeros(volatile uint32_t* ptr, size_t amount) {
  for (size_t i = 0; i < amount; ++ i) {
    ptr[i] = 0;
  }
}


void memcpy_volatile(volatile void* source, volatile void* target, size_t length) {
  for (size_t i = 0; i < length; ++i) {
    *((char*) target + i) = *((char*) source + i);
  }
}


void start_run(void) {
  set_rst_value(rst_reset_pha_hist_ch0, 0);
  set_rst_value(rst_reset_pha_hist_ch1, 0);
  set_rst_value(rst_reset_pha_hist_ch0, 1);
  set_rst_value(rst_reset_pha_hist_ch1, 1);

  // set timer amounts
  // set_config_value(config_timer_preset_ch0, 625000000);
  // set_config_value(config_timer_preset_ch1, 625000000);
  set_config_value(config_timer_preset_ch0, 1 >> 10);
  set_config_value(config_timer_preset_ch1, 1 >> 10);

  // set timers to run
  set_rst_value(rst_timer_run_stop_ch0, 1);
  set_rst_value(rst_timer_run_stop_ch1, 1);

  // reset timers
  set_rst_value(rst_reset_timer_ch0, 0);
  set_rst_value(rst_reset_timer_ch1, 0);
  set_rst_value(rst_reset_timer_ch0, 1);
  set_rst_value(rst_reset_timer_ch1, 1);

}


void configure_mca(void) {
  // configure the fpga config memory
  set_rst_value(rst_sample_rate_mode, 0);
  set_config_value(config_adc_divider, 1);
  set_config_value(config_pha_delay_ch0, 100);
  set_config_value(config_pha_delay_ch1, 100);

  // configure amplitude thresholds
  set_config_value(config_pha_min_threshold_ch0, 20);
  set_config_value(config_pha_max_threshold_ch0, 4090);
  set_config_value(config_pha_min_threshold_ch1, 20);
  set_config_value(config_pha_max_threshold_ch1, 4090);

  // don't use negation as the pulses are positive
  set_rst_value(rst_negator_enable_ch0, 0);
  set_rst_value(rst_negator_enable_ch1, 0);
}


int main(void) {
  if (setup_fpga()) perror("setup failed");
  configure_mca();
  fprintf(stderr, "configuring mca\n");
  start_run();
  fprintf(stderr, "starting run\n\n");
  // while (*(uint64_t*) sts) fprintf(stderr, "running...\n");
  uint64_t timer_0, timer_1, timer_2, timer_3;
  while (1) {
    read_status(sts_timer_ch0, &timer_0);
    read_status(sts_timer_ch1, &timer_1);
    read_status(sts_timer_ch2, &timer_2);
    read_status(sts_timer_ch3, &timer_3);
    for (int i = 0; i < 256; ++i) fprintf(stderr, "\b");
    fprintf(stderr, "timer is %llu, %llu, %llu, %llu", timer_0, timer_1, timer_2, timer_3);
 }
  return 0;
}
