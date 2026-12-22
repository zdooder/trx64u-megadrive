-- Work RAM and VRAM for the Megadrive machine.
-- fpgagen keeps both in SDRAM behind chameleon_sdram, whose licence allows reuse
-- only in a Turbo Chameleon 64 design. This module is new. It answers the same
-- toggle handshake (ack follows req, the data word is valid on the clock ack
-- catches req): 64 KiB of 68000 work RAM and 64 KiB of VRAM, each one write
-- port with constant byte enables. The cartridge is not stored here.
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;

entity md_mem is
	port (
		clk      : in  std_logic;
		reset_n  : in  std_logic;

		romwr_req : in  std_logic;
		romwr_ack : out std_logic;
		romwr_we  : in  std_logic;
		romwr_a   : in  std_logic_vector(21 downto 1);
		romwr_d   : in  std_logic_vector(15 downto 0);
		romwr_q   : out std_logic_vector(15 downto 0);

		ram68k_req : in  std_logic;
		ram68k_ack : out std_logic;
		ram68k_we  : in  std_logic;
		ram68k_a   : in  std_logic_vector(15 downto 1);
		ram68k_d   : in  std_logic_vector(15 downto 0);
		ram68k_q   : out std_logic_vector(15 downto 0);
		ram68k_u_n : in  std_logic;
		ram68k_l_n : in  std_logic;

		vram_req : in  std_logic;
		vram_ack : out std_logic;
		vram_we  : in  std_logic;
		vram_a   : in  std_logic_vector(15 downto 1);
		vram_d   : in  std_logic_vector(15 downto 0);
		vram_q   : out std_logic_vector(15 downto 0);
		vram_u_n : in  std_logic;
		vram_l_n : in  std_logic;

		initDone : out std_logic
	);
end md_mem;

architecture rtl of md_mem is
	type ram_t is array (0 to 32767) of std_logic_vector(15 downto 0);
	signal wram : ram_t := (others => (others => '0'));
	signal vrm  : ram_t := (others => (others => '0'));
	attribute ram_style : string;
	attribute ram_style of wram : signal is "block";
	attribute ram_style of vrm  : signal is "block";

	signal w_ack, v_ack : std_logic := '0';
	signal w_arm, v_arm : std_logic := '0';
	signal w_q, v_q     : std_logic_vector(15 downto 0) := (others => '0');
	signal init_r       : std_logic := '0';
	signal init_cnt     : unsigned(2 downto 0) := (others => '0');
begin
	-- The boot copier writes the cartridge through romwr. The app has already
	-- placed the image in DDR2, so a write is acknowledged and dropped.
	romwr_ack <= romwr_req;
	romwr_q   <= (others => '1');

	ram68k_ack <= w_ack;
	ram68k_q   <= w_q;
	vram_ack   <= v_ack;
	vram_q     <= v_q;
	initDone   <= init_r;

	process (clk)
		variable wa, va : integer range 0 to 32767;
	begin
		if rising_edge(clk) then
			if reset_n = '0' then
				w_ack <= ram68k_req;
				v_ack <= vram_req;
				w_arm <= '0';
				v_arm <= '0';
				init_r <= '0';
				init_cnt <= (others => '0');
			else
				if init_r = '0' then
					if init_cnt = "111" then
						init_r <= '1';
					else
						init_cnt <= init_cnt + 1;
					end if;
				end if;

				wa := to_integer(unsigned(ram68k_a));
				if w_arm = '1' then
					w_ack <= ram68k_req;
					w_arm <= '0';
				elsif ram68k_req /= w_ack then
					if ram68k_we = '1' then
						if ram68k_l_n = '0' then
							wram(wa)(7 downto 0) <= ram68k_d(7 downto 0);
						end if;
						if ram68k_u_n = '0' then
							wram(wa)(15 downto 8) <= ram68k_d(15 downto 8);
						end if;
					end if;
					w_q <= wram(wa);
					w_arm <= '1';
				end if;

				va := to_integer(unsigned(vram_a));
				if v_arm = '1' then
					v_ack <= vram_req;
					v_arm <= '0';
				elsif vram_req /= v_ack then
					if vram_we = '1' then
						if vram_l_n = '0' then
							vrm(va)(7 downto 0) <= vram_d(7 downto 0);
						end if;
						if vram_u_n = '0' then
							vrm(va)(15 downto 8) <= vram_d(15 downto 8);
						end if;
					end if;
					v_q <= vrm(va);
					v_arm <= '1';
				end if;
			end if;
		end if;
	end process;
end rtl;
