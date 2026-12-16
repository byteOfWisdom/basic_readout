#!python3
import tomllib as toml
from sys import argv


config_field = [
  "config_adc_divider",
  "config_timer_preset_ch0",
  "config_pha_delay_ch0",
  "config_pha_min_threshold_ch0",
  "config_pha_max_threshold_ch0",
  "config_timer_preset_ch1",
  "config_pha_delay_ch1",
  "config_pha_min_threshold_ch1",
  "config_pha_max_threshold_ch1"
]


if __name__ == "__main__":
    config_file = argv[1] if len(argv) > 1 else "./default_config.toml"
    fp = open(config_file, "rb")
    config_data = toml.load(fp)
    fp.close()

    valid_cfg = True
    for field in config_field:
        if field not in config_data["mca_config"].keys():
            valid_cfg = False
            print(f"missing {field} in config")
    if not valid_cfg:
        print("exiting without launching")
        exit(1)

    print("starting rdo now")
    i
    
