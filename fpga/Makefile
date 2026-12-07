NAME = mcpha
PART = xc7z010clg400-1
PROC = ps7_cortexa9_0

VIVADO = vivado -nolog -nojournal -mode batch

all:
	mkdir -p tmp/
	make $(NAME).xpr
	make bin

bin:
	make $(NAME).bit
	echo "all:{ tmp/$(NAME).bit}" > tmp/$(NAME).bif
	bootgen -arch zynq -process_bitstream bin -o tmp/$(NAME).bit.bin -w -image tmp/$(NAME).bif
	
sim:
	$(VIVADO) -source scripts/simulation.tcl -tclargs $* $(NAME)

%.bit:
	$(VIVADO) -source scripts/bitstream.tcl -tclargs $*

%.xpr:
	$(VIVADO) -source scripts/project.tcl -tclargs $* $(PART)
	

# tmp/%.xpr: tmp/%.xpr: projects/% $(addprefix tmp/, $(CORES))
# 	$(VIVADO) -source scripts/project.tcl -tclargs $*
