#!python3
import tomllib as toml
from sys import argv
import subprocess as sp
from io import StringIO
import numpy as np
from matplotlib import pyplot as plt


def run_ssh(on, cmd):
    sp_cmd = ["ssh", on, cmd]
    print(sp_cmd)
    res = sp.run(sp_cmd, capture_output=True)
    return res


def run_scp(on, files):
    for file in files:
        sp_cmd = ["scp", file, on + ":~/testing/"]
        res = sp.run(sp_cmd)


config_field = [
  "config_adc_divider",
  "config_pha_delay_ch0",
  "config_pha_delay_ch1",
  "config_timer_preset_ch0",
  "config_timer_preset_ch1",
  "config_pha_min_threshold_ch0",
  "config_pha_min_threshold_ch1",
  "config_pha_max_threshold_ch0",
  "config_pha_max_threshold_ch1"
]


if __name__ == "__main__":
    config_file = "./default_config.toml"
    replace_args = argv[1:]
    if len(argv) > 1 and ".toml" in argv[1]:
        config_file = argv[1]
        replace_args = argv[2:]

    fp = open(config_file, "rb")
    config_data = toml.load(fp)
    fp.close()

    for arg in replace_args:
        key, value = tuple(arg.split("="))
        if key in config_data["readout_config"]:
            config_data["readout_config"][key] = int(value)
        if key in config_data["mca_config"]:
            config_data["mca_config"][key] = int(value)


    valid_cfg = True
    for field in config_field:
        if field not in config_data["mca_config"].keys():
            valid_cfg = False
            print(f"missing {field} in config")
    if not valid_cfg:
        print("exiting without launching")
        exit(1)

    print("starting rdo now")
    rdo_config = config_data["readout_config"]

    if rdo_config["reload_fpga"]:
        load_res = run_ssh(rdo_config["board_ssh"], "/opt/redpitaya/bin/fpgautil -b ~/mcpha.bit.bin")
        print(load_res.stdout)
        print(load_res.stderr)
        
    
    if rdo_config["rebuild_server"]:
        print("rebuilding readout program")
        run_scp(rdo_config["board_ssh"], ["Makefile", "mcpha-server.c", "fpga_config_fields.h"])
        run_ssh(rdo_config["board_ssh"], "cd ~/testing/ && make")

    numerical_arg_list = [str(config_data["mca_config"][key]) for key in config_field]
    str_args = " ".join(numerical_arg_list)
    res = run_ssh(rdo_config["board_ssh"], f"cd ~/testing/ && ./mcpha-server {str_args} {int(rdo_config["use_channel_0"])} {int(rdo_config["use_channel_1"])}")
    print(res.stderr)
    hist_0, hist_1 = np.genfromtxt(StringIO(res.stdout.decode("utf-8")), unpack=True)
    plt.stairs(hist_0)
    plt.stairs(hist_1)
    plt.show()
