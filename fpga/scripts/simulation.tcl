create_project -part xc7z020clg400-1 -force redpitaya ./tmp/sim
# open_project tmp/$project_name.xpr

set path_brd ../../brd
set path_rtl cores
# set path_ip      ip
# set path_ip_top  ../../ip/ip
set path_bd  tmp/sim/redpitaya.gen/sources_1/bd/system/hdl
set path_sdc cfg/
set path_tbn tbn
set path_tbn_top ../../tbn

set path_sdc_prj sdc

set repos $path_tbn_top\ $path_ip
set_property ip_repo_paths $repos [current_project]

set defines SIMULATION\ ${def_name}\ ${def_model}
set_property verilog_define $defines [get_filesets sim_1]

set binfiles $path_tbn_top/dac_src_ch1.bin\ $path_tbn_top/adc_src_ch2.bin\ $path_tbn_top/adc_src_ch3.bin\ $path_tbn_top/adc_src_ch0.bin\ $path_tbn_top/dac_src_ch0.bin\ $path_tbn_top/adc_src_ch1.bin\ $path_tbn_top/gpio_src_out.bin


# generate SDK files
generate_target all [get_files    system.bd]

################################################################################
# read files:
# 1. RTL design sources
# 2. IP database files
# 3. constraints
################################################################################

add_files                         ../../rtl/$path_rtl
add_files                         $path_rtl
#add_files                         $path_bd
add_files                         $path_tbn
add_files                         $path_tbn_top


import_files 

update_compile_order -fileset sim_1
update_compile_order -fileset sources_1

set_property top top_tb [get_filesets sim_1]

# launch_simulation -simset sim_1 -mode post-synthesis -type functional
launch_simulation
