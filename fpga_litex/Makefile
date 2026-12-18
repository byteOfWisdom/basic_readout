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
	ssh $(REMOTE) '/opt/redpitaya/bin/fpgautil -b ~/mca_lx/redpitaya.bit.bin'

build_remote:
	ssh $(REMOTE) 'cd ~/mca_lx && make build'

clean:
	ssh $(REMOTE) 'rm -r ~/mca_lx'
