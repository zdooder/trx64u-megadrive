# SPDX-License-Identifier: GPL-3.0-or-later
# Genesis clocks (md_clk = MMCM CLKOUT0, mem_clk = CLKOUT1) share one VCO and
# a 2x ratio, so they stay in one group and stay timed against each other.
# The host's set_clock_groups (host/pins.xdc) never names them, so
# Vivado treated every CDC as a 0.23 ns phase-aligned hop (WNS -4.77 ns).
# One group with no peer: these two are asynchronous to every other clock.
set_clock_groups -asynchronous \
  -group [get_clocks -include_generated_clocks -of_objects \
    [get_pins {l2/clocks/mmcm/CLKOUT0 l2/clocks/mmcm/CLKOUT1}]]
