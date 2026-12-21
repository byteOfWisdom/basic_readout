#!/usr/bin/env python3

from migen import *

from litex.gen import *

from litex_boards.platforms import redpitaya


from litex.soc.cores.clock import *
from litex.soc.integration.soc import *
from litex.soc.integration.soc import SoCRegion
from litex.soc.integration.builder import *
from litex.soc.interconnect.csr import *
from litex.soc.cores.dma import *
from litex.soc.interconnect.wishbone import *


class AdcLedMapper(LiteXModule):
    def __init__(self, pads, adc):
        self.pads = pads
        self.n = len(pads)

        self.adc = adc
        self.comb += self.pads.eq(self.adc.data_a[-self.n:])   


class CsrLedMapper(LiteXModule):
    def __init__(self, pads, csr_signal):
        self.pads = pads
        self.n = len(pads)

        self.sig = csr_signal
        self.comb += self.pads.eq(self.sig[:self.n])   


class MemMod(LiteXModule):
    def __init__(self):
        self.size = (1 << 14)
        self.bus = wishbone.Interface()
        # self.mem = wishbone.SRAM(self.size, bus=self.bus, write_only=True)
        self.mem = WishboneDMAWriter(self.bus)
        # self.sync += self.bus.write(self.counter, 43)


class AdcStreamer(LiteXModule):
    def __init__(self, adc):
        self.bus = wishbone.Interface()
        self.adc = adc
        self.source = stream.Endpoint([("data", 32)])
        self.comb += [self.source.data.eq(self.adc.data_a)]


class CircBuffer(LiteXModule):
    def __init__(self):
        self.sink = stream.Endpoint([("data", 32)])
        self.addr = Signal(32)
        self.source = stream.Endpoint([("address", 32), ("data", 32)])
        self.comb += [
            self.source.data.eq(self.sink.data),
            self.source.address.eq(self.addr),
            self.source.valid.eq(self.sink.valid),
            self.sink.ready.eq(self.source.ready),
        ]
        self.sync += [If(self.sink.valid & self.sink.ready, self.addr.eq(self.addr + 1))]


class AdcCsrMapper(LiteXModule):
    def __init__(self, csr, adc):
        self.n = 14
        self.csr = csr
        self.sig = self.csr.fields
        self.adc = adc
        self.comb += self.sig.adc_a_out.eq(self.adc.data_a)
        self.comb += self.sig.adc_b_out.eq(self.adc.data_b)


# CRG ----------------------------------------------------------------------------------------------

class _CRG(LiteXModule):
    def __init__(self, platform, sys_clk_freq, use_ps7_clk=False):
        self.rst    = Signal()
        self.cd_sys = ClockDomain()

        # # #

        if use_ps7_clk:
            assert sys_clk_freq == 125e6
            self.comb += ClockSignal("sys").eq(ClockSignal("ps7"))
            self.comb += ResetSignal("sys").eq(ResetSignal("ps7") | self.rst)
        else:
            self.pll = pll = S7PLL(speedgrade=-1)
            self.comb += pll.reset.eq(self.rst)
            pll.register_clkin(platform.request(platform.default_clk_name), platform.default_clk_freq)
            pll.create_clkout(self.cd_sys,      sys_clk_freq)
            platform.add_false_path_constraints(self.cd_sys.clk, pll.clkin) # Ignore sys_clk to pll.clkin path created by SoC's rst.

# BaseSoC ------------------------------------------------------------------------------------------

class BaseSoC(SoCCore):
    def __init__(self, board, sys_clk_freq=100e6, with_led_chaser=True, **kwargs):
        platform = redpitaya.Platform(board)

        # CRG --------------------------------------------------------------------------------------
        use_ps7_clk  = (kwargs.get("cpu_type", None) == "zynq7000")
        sys_clk_freq = 125e6 if use_ps7_clk else sys_clk_freq
        self.crg = _CRG(platform, sys_clk_freq, use_ps7_clk)

        # SoCCore ----------------------------------------------------------------------------------
        if kwargs["uart_name"] == "serial":
            if kwargs.get("uart_name", "serial") == "serial": kwargs["uart_name"] = "usb_uart"
        if kwargs.get("cpu_type", None) == "zynq7000":
            kwargs["integrated_sram_size"] = 0
            kwargs["with_uart"]            = False
        SoCCore.__init__(self, platform, sys_clk_freq, ident="LiteX SoC on Redpitaya", **kwargs)

        # Zynq7000 Integration ---------------------------------------------------------------------
        if kwargs.get("cpu_type", None) == "zynq7000":
            self.cpu.set_ps7(name="Zynq",
                config={
                    **platform.ps7_config,
                    "PCW_FPGA0_PERIPHERAL_FREQMHZ"     : sys_clk_freq / 1e6,
                    "PCW_SDIO_PERIPHERAL_FREQMHZ"      : "125",
                    "PCW_ACT_ENET0_PERIPHERAL_FREQMHZ" : "125.000000",
                    "PCW_ENET0_RESET_ENABLE"           : "0",
                })
            self.bus.add_region("sram", SoCRegion(
                origin = self.cpu.mem_map["sram"],
                size   = 512 * MEGABYTE - self.cpu.mem_map["sram"])
            )

            self.bus.add_region("rom", SoCRegion(
                origin = self.cpu.mem_map["rom"],
                size   = 256 * MEGABYTE // 8,
                linker = True)
            )


            # NOTE: io0 seems to be declared by default
            # self.bus.add_region("io0", SoCRegion(
            #         origin = self.cpu.mem_map["csr"] + 0x10000,
            #         size = (1 << 14) * 8,
            # ))
            self.constants["CONFIG_CLOCK_FREQUENCY"] = 666666687
            self.bus.add_region("flash", SoCRegion(origin=0xFC00_0000, size=0x4_0000, mode="rwx"))

            # Enable UART0.
            self.cpu.add_uart(0, "MIO 14 .. 15")

            # Enable SDIO.
            self.cpu.add_sdio(0, "MIO 40 .. 45", None, None, None)

            # Enable Ethernet.
            self.cpu.add_ethernet(0, "MIO 16 .. 27", "MIO 52 .. 53")

            self.cpu.set_libxil({
                "STDOUT_BASEADDRESS"            : "XPS_UART0_BASEADDR",
                "XPAR_PS7_DDR_0_S_AXI_BASEADDR" : "0x00100000",
                "XPAR_PS7_DDR_0_S_AXI_HIGHADDR" : "0x1FFFFFFF",
            })

        # CSR interfacing --------------------------------------------------------------------------
        self.control = CSRStatus(fields=[
                                      CSRField(name="adc_a_out", size=16, offset=0),
                                      CSRField(name="adc_b_out", size=16, offset=16),
                                  ])

        # self.dma = MemMod()
        io_start_addr = self.bus.io_regions["io0"].origin + 0x10000
        dma_size = (1 << 14)

        bus = wishbone.Interface()
        self.wdma = WishboneDMAWriter(bus)
        self.bus.add_master("w2dma", master=bus)
        # dma_region = SoCRegion(origin=io_start_addr, size=dma_size, cached=False)
        # self.bus.add_slave("dma_test", self.dma.bus, dma_region)

        # print(self.bus)
        self.dbg_spam = AdcStreamer(platform.request("adc"))
        self.cb = CircBuffer()

        self.comb += [
            # self.dbg_spam.source.connect(self.wdma.sink)
            self.dbg_spam.source.connect(self.cb.sink),
            self.cb.source.connect(self.wdma.sink)
        ]

        
        # self.bus.add_slave("dbg_spam", self.dbg_spam.bus)



        # ADC --------------------------------------------------------------------------------------
        # self.adc_out = AdcCsrMapper(self.control, platform.request("adc"))
        # Leds -------------------------------------------------------------------------------------
        # self.leds = AdcLedMapper(platform.request_all("user_led"), platform.request("adc"))
        # self.leds = CsrLedMapper(platform.request_all("user_led"), self.control.fields.test)
        

# Build --------------------------------------------------------------------------------------------

def main():
    from litex.build.parser import LiteXArgumentParser
    parser = LiteXArgumentParser(platform=redpitaya.Platform, description="LiteX SoC on Red Pitaya.")
    parser.add_target_argument("--sys-clk-freq", default=125e6, type=float, help="System clock frequency.")
    parser.add_target_argument("--board",        default="redpitaya14",     help="Board type (redpitaya14 or redpitaya16).")
    parser.set_defaults(cpu_type="zynq7000")
    parser.set_defaults(no_uart=True)
    args = parser.parse_args()

    if args.cpu_type == "zynq7000":
        args.no_compile_software = True # otherwise fails

    soc = BaseSoC(
        board        = args.board,
        sys_clk_freq = args.sys_clk_freq,
        **parser.soc_argdict
    )
    builder = Builder(soc, **parser.builder_argdict)
    if args.build:
        builder.build(**parser.toolchain_argdict)

    if args.load:
        prog = soc.platform.create_programmer()
        prog.load_bitstream(builder.get_bitstream_filename(mode="sram"), device=1)

if __name__ == "__main__":
    main()
