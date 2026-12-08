#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
// #include <string.h>
#include <unistd.h>
#include <fcntl.h>
// #include <math.h>
// #include <pthread.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <stdbool.h>

volatile void *cfg;
volatile int32_t *gen;
volatile void *sts;
volatile uint32_t *hst[2];

typedef enum {
  ch1,
  ch2
} channel_t;

int setup_fpga(void);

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

typedef enum {
  config_adc_divider,
  config_timer_preset_ch0,
  config_pha_delay_ch0,
  config_pha_min_threshold_ch0,
  config_pha_max_threshold_ch0,
  config_timer_preset_ch1,
  config_pha_delay_ch1,
  config_pha_min_threshold_ch1,
  config_pha_max_threshold_ch1,
  config_iir_filter_gain,
  config_iir_filter_fall_time,
  config_iir_filter_rise_time,
  config_iir_filter_lower_limit,
  config_iir_filter_upper_limit
} config_fields_t ;

typedef enum {
  rst_reset_pha_hist_ch0,
  rst_reset_timer_ch0,
  rst_timer_run_stop_ch0,
  rst_sample_rate_mode,
  rst_negator_enable_ch0,
  rst_reset_pha_hist_ch1,
  rst_reset_timer_ch1,  
  rst_timer_run_stop_ch1,
  rst_negator_enable_ch1,
  rst_reset_generator,
} rst_fields_t;


const size_t config_offsets[] = {32, 64, 128, 144, 160, 192, 256, 272, 288, 576, 608, 640, 672, 704, 720, 736, 752, 768, 768 + 16};

const size_t rst_offsets[] = {0, 1, 2, 3, 4, 8, 9, 10, 12, 16, 17, 18, 19, 20, 21, 31, 32};

void set_config_value(config_fields_t field, uint64_t value) {
  size_t mem_width = config_offsets[field] - config_offsets[field + 1];
  size_t byte_offset = config_offsets[field] / 8;
  volatile void* start_addr = (void*) ((char*) cfg + byte_offset);
  if (mem_width == 16) *(uint16_t *) start_addr = (uint16_t) value;
  if (mem_width == 32) *(uint32_t *) start_addr = (uint32_t) value;
  if (mem_width == 64) *(uint64_t *) start_addr = (uint64_t) value;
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


void write_zeros(volatile uint32_t* ptr, size_t amount) {
  for (size_t i = 0; i < amount; ++ i) {
    ptr[i] = 0;
  }
}


void start_run(void) {
  set_rst_value(rst_reset_pha_hist_ch0, 0);
  set_rst_value(rst_reset_pha_hist_ch1, 0);

  write_zeros(hst[0], 16384);
  write_zeros(hst[1], 16384);

  set_rst_value(rst_reset_timer_ch0, 0);
  set_rst_value(rst_reset_timer_ch1, 0);

  set_rst_value(rst_timer_run_stop_ch0, 1);
  set_rst_value(rst_timer_run_stop_ch1, 1);
}


void configure_mca(void) {
  // configure the fpga config memory
  set_rst_value(rst_sample_rate_mode, 0);
  set_config_value(config_adc_divider, 1);
  set_config_value(config_timer_preset_ch0, 1 >> 16);
  set_config_value(config_timer_preset_ch1, 1 >> 16);
  set_config_value(config_pha_delay_ch0, 0);
  set_config_value(config_pha_delay_ch1, 0);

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
  fprintf(stderr, "starting run\n");
  while ((uint64_t) sts) fprintf(stderr, "running...\n");
  for (size_t i = 0; i < 16384; ++i) {
    printf("%u, %u\n", hst[0][i], hst[1][i]);
  }
  return 0;
}
