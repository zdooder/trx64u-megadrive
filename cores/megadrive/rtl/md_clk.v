// SPDX-License-Identifier: GPL-3.0-or-later
// Genesis clocks from the host's cpu_clk (100 MHz, host/top.v CLKOUT2).
// 100 MHz * 21.5 / 2 = 1075 MHz VCO. /20 = 53.75 MHz (NTSC master is 53.693175,
// 0.11 % fast). /10 = 107.5 MHz, the memory clock fpgagen runs at twice the master.
`timescale 1ns / 1ps
module md_clk (
    input  wire cpu_clk,
    input  wire cpu_rst,
    output wire md_clk,
    output wire mem_clk,
    output wire locked
);
    wire fb, c0, c1;
    MMCME2_BASE #(
        .CLKIN1_PERIOD(10.0),
        .DIVCLK_DIVIDE(2),
        .CLKFBOUT_MULT_F(21.5),
        .CLKOUT0_DIVIDE_F(20.0),
        .CLKOUT1_DIVIDE(10)
    ) mmcm (
        .CLKIN1(cpu_clk), .CLKFBIN(fb), .CLKFBOUT(fb),
        .CLKOUT0(c0), .CLKOUT1(c1),
        .LOCKED(locked), .RST(cpu_rst), .PWRDWN(1'b0),
        .CLKOUT0B(), .CLKOUT1B(), .CLKOUT2(), .CLKOUT2B(), .CLKOUT3(),
        .CLKOUT3B(), .CLKOUT4(), .CLKOUT5(), .CLKOUT6(), .CLKFBOUTB()
    );
    BUFG bg0 (.I(c0), .O(md_clk));
    BUFG bg1 (.I(c1), .O(mem_clk));
endmodule
