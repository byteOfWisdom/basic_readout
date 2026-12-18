14.12. - 18.12

- talk

- moving to liteX

- CSR works ootb
- simple led blinks also easy

- litex exports memory mappings to build/mem.json -> read from there

- for bigger stuff "HostBridge"s are to be used
- for zynq devices "DevMem" Host bridge is available

- seems like dma.py in litex/soc/cores and a wishbone bus are the only options here
- someone had the exact same issue as me [https://github.com/enjoy-digital/litex/issues/1667](here)

- maybe wishboneSRAM is better?? 

- https://github.com/fjullien/migen_litex_tutorials/blob/c737cea75977eacd8e85cdbc85c0d26f1de3adb6/arty_a7/step13/solution/s2dma.py
