PY = python
REMOTE = root@131.220.221.6
BUILD = build/redpitaya

test:
	$(PY) mca.py

build:
	$(PY) mca.py --build

upload:
	ssh $(REMOTE) 'mkdir -p ~/mca_lx'
	scp $(BUILD)/gateware/redpitaya.bit.bin $(REMOTE):~/mca_lx/
	scp $(BUILD)/software/include/generated/* $(REMOTE):~/mca_lx/
	scp firmware/main.c $(REMOTE):~/mca_lx/
	scp firmware/Makefile $(REMOTE):~/mca_lx/

build_remote:
	ssh $(REMOTE) 'cd ~/mca_lx && make build'
