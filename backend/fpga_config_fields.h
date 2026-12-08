#include<stdlib.h>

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

typedef enum {
  sts_timer_ch0,
  sts_timer_ch1,
  sts_timer_ch2,
  sts_timer_ch3,
  sts_ram_writer_status,
  sts_generator_fifo_use,
} status_fields_t;

const size_t config_offsets[] = {32, 64, 128, 144, 160, 192, 256, 272, 288, 576, 608, 640, 672, 704, 720, 736, 752, 768};
const size_t config_widths[] = { 16, 64, 16,  16,  64,  16,  16,  16,  16,  32,  32,  32,  16,  16,  16,  16,  16,  16};

const size_t sts_offsets[] = {0,  64, 128, 192, 288, 336};
const size_t sts_widths[] = { 64, 64, 64,  64,  32,  16};

const size_t rst_offsets[] = {0, 1, 2, 3, 4, 8, 9, 10, 12, 16, 17, 18, 19, 20, 21, 31, 32};

