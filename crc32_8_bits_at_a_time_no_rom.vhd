--
-- Arquiteturas de Alto Desempenho 2026/2027 -- second practical assignment (AAD_A2)
--
-- 32-bit cyclic redundancy check (the one of the cksum program) computed EIGHT BITS (one byte) AT A TIME,
-- WITHOUT A ROM
--
-- This circuit is the same as crc32_8_bits_at_a_time, except that the 256x32 ROM was replaced by a small
-- block of xor gates (entity crc32_xor_table, which has the same ports as the ROM).
--
-- How the ROM can be replaced by logic
--
--   The ROM holds crc_table[a] = a(x) * x^32 mod P(x), where a(x) = a_7 x^7 + ... + a_1 x + a_0.
--   Computing a remainder modulo P(x), with arithmetic modulo 2, is a LINEAR operation, so
--
--     crc_table[a] = a_0*crc_table[1] xor a_1*crc_table[2] xor ... xor a_7*crc_table[128]
--
--   with (these are the 8 entries listed in the comments of cksum_8_bits_at_a_time.c)
--
--     crc_table[  1] = 0x04C11DB7 = P            crc_table[ 16] = 0x4C11DB70 = P<<4
--     crc_table[  2] = 0x09823B6E = P<<1         crc_table[ 32] = 0x9823B6E0 = P<<5
--     crc_table[  4] = 0x130476DC = P<<2         crc_table[ 64] = 0x34867077 = (P<<6) xor P
--     crc_table[  8] = 0x2608EDB8 = P<<3         crc_table[128] = 0x690CE0EE = (P<<7) xor (P<<1)
--
--   Looking at bit j only, bit j of crc_table[a] is the xor of the address bits a_k for which bit j of
--   crc_table[1 << k] is 1. For example, bit 0 is 1 only in crc_table[1] and in crc_table[64], so
--   data(0) = a(0) xor a(6). Each of the 32 output bits is therefore the parity of a fixed subset of the
--   8 address bits: 82 two-input xor gates in total (instead of 256x32 = 8192 bits of ROM).
--
--   The equations below were produced by "./gen_crc32_vhdl xor"; the testbench table_tb.vhd checks,
--   exhaustively, that this block and the ROM produce the same output for all 256 addresses.
--
-- Complete circuit: 32 D flip-flops, 8 xor gates for (s >> 24) ^ c, 82 xor gates for the table, and 24 xor
-- gates for (s << 8) ^ table (the 8 least significant bits of s << 8 are zero, so no gates are needed there).
--

library IEEE;
use IEEE.std_logic_1164.all;

--
-- replacement of the 256x32 ROM: data = crc_table[address]
--

entity crc32_xor_table is
  port(address : in  std_logic_vector(7 downto 0);
       data    : out std_logic_vector(31 downto 0));
end crc32_xor_table;

architecture behavioral of crc32_xor_table is
  signal a : std_logic_vector(7 downto 0);
begin
  a <= address;
  data( 0) <= a(0) xor a(6);
  data( 1) <= a(0) xor a(1) xor a(6) xor a(7);
  data( 2) <= a(0) xor a(1) xor a(2) xor a(6) xor a(7);
  data( 3) <= a(1) xor a(2) xor a(3) xor a(7);
  data( 4) <= a(0) xor a(2) xor a(3) xor a(4) xor a(6);
  data( 5) <= a(0) xor a(1) xor a(3) xor a(4) xor a(5) xor a(6) xor a(7);
  data( 6) <= a(1) xor a(2) xor a(4) xor a(5) xor a(6) xor a(7);
  data( 7) <= a(0) xor a(2) xor a(3) xor a(5) xor a(7);
  data( 8) <= a(0) xor a(1) xor a(3) xor a(4);
  data( 9) <= a(1) xor a(2) xor a(4) xor a(5);
  data(10) <= a(0) xor a(2) xor a(3) xor a(5);
  data(11) <= a(0) xor a(1) xor a(3) xor a(4);
  data(12) <= a(0) xor a(1) xor a(2) xor a(4) xor a(5) xor a(6);
  data(13) <= a(1) xor a(2) xor a(3) xor a(5) xor a(6) xor a(7);
  data(14) <= a(2) xor a(3) xor a(4) xor a(6) xor a(7);
  data(15) <= a(3) xor a(4) xor a(5) xor a(7);
  data(16) <= a(0) xor a(4) xor a(5);
  data(17) <= a(1) xor a(5) xor a(6);
  data(18) <= a(2) xor a(6) xor a(7);
  data(19) <= a(3) xor a(7);
  data(20) <= a(4);
  data(21) <= a(5);
  data(22) <= a(0);
  data(23) <= a(0) xor a(1) xor a(6);
  data(24) <= a(1) xor a(2) xor a(7);
  data(25) <= a(2) xor a(3);
  data(26) <= a(0) xor a(3) xor a(4) xor a(6);
  data(27) <= a(1) xor a(4) xor a(5) xor a(7);
  data(28) <= a(2) xor a(5) xor a(6);
  data(29) <= a(3) xor a(6) xor a(7);
  data(30) <= a(4) xor a(7);
  data(31) <= a(5);
end behavioral;


library IEEE;
use IEEE.std_logic_1164.all;

--
-- the CRC circuit (same ports as crc32_8_bits_at_a_time, so the same testbench can be used)
--

entity crc32_8_bits_at_a_time_no_rom is
  port(clock    : in  std_logic;
       reset    : in  std_logic;                      -- asynchronous reset, active high
       enable   : in  std_logic;                      -- when '1', new_byte is processed on the rising clock edge
       new_byte : in  std_logic_vector(7 downto 0);
       crc32    : out std_logic_vector(31 downto 0));
end crc32_8_bits_at_a_time_no_rom;

architecture behavioral of crc32_8_bits_at_a_time_no_rom is
  signal s          : std_logic_vector(31 downto 0); -- the current remainder (register)
  signal s_next     : std_logic_vector(31 downto 0); -- the next remainder
  signal index      : std_logic_vector(7 downto 0);  -- (s >> 24) ^ c
  signal table_data : std_logic_vector(31 downto 0); -- crc_table[(s >> 24) ^ c], computed with xor gates
begin
  index <= s(31 downto 24) xor new_byte;

  table : entity work.crc32_xor_table(behavioral)
          port map(address => index,
                   data    => table_data);

  s_next <= (s(23 downto 0) & x"00") xor table_data;

  -- 32-bit register (32 D flip-flops with asynchronous reset and clock enable)
  state : process(clock,reset)
  begin
    if reset = '1' then
      s <= (others => '0');
    elsif rising_edge(clock) then
      if enable = '1' then
        s <= s_next;
      end if;
    end if;
  end process;

  crc32 <= not s;
end behavioral;
