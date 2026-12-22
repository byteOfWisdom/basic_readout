PY = python
REMOTE = root@131.220.221.6
BUILD = build/redpitaya

.PHONY: build upload load

test:
	$(PY) mca.py

all:
	make upload
	make load
	make build-remote

build:
	$(PY) mca.py --build
	$(PY) make_csr_header.py
	cp build/redpitaya/software/include/generated/mem.h firmware/

upload:
	ssh $(REMOTE) 'mkdir -p ~/mca_lx'
	scp $(BUILD)/gateware/redpitaya.bit.bin $(REMOTE):~/mca_lx/
	scp ./firmware/* $(REMOTE):~/mca_lx/


load:
	ssh $(REMOTE) '/opt/redpitaya/bin/fpgautil -b ~/mca_lx/redpitaya.bit.bin'


build-remote:
	ssh $(REMOTE) 'cd ~/mca_lx && make build'


run-remote:
	ssh $(REMOTE) 'cd ~/mca_lx && ./build'

clean:
	ssh $(REMOTE) 'rm -r ~/mca_lx'
