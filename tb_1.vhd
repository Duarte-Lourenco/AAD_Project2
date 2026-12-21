--
-- testbench for the 32-bit CRC computed 1 bit at a time
--
library IEEE;
use IEEE.std_logic_1164.all;
use std.env.finish;

entity crc_tb is
end crc_tb;

architecture stimulus of crc_tb is
  signal s_clock   : std_logic;
  signal s_reset   : std_logic;
  signal s_enable  : std_logic;
  signal s_new_bit : std_logic;
  signal s_crc32   : std_logic_vector(31 downto 0);
begin
  uut : entity work.crc32_1_bit_at_a_time(behavioral)
               port map(clock   => s_clock,
                        reset   => s_reset,
                        enable  => s_enable,
                        new_bit => s_new_bit,
                        crc32   => s_crc32);
  --
  -- clock with a period of 100ps, with up transitions at 50ps, 150ps, ...
  --
  clock : process
  begin
    s_clock <= '0';
    wait for 50 ps;
    s_clock <= '1';
    wait for 50 ps;
  end process;
  --
  -- bit inputs
  --
  bit_inputs : process
  begin
    -- reset
    s_reset <= '1';
    s_enable <= '0';
    s_new_bit <= 'U';
    wait for 125 ps; -- s_new_bit will change at 125ps, 225ps, ...
    s_reset <= '0';
    s_enable <= '1';
    -- bit 0
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 1
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 2
    s_new_bit <= '1';
    wait for 100 ps;
    -- bit 3
    s_new_bit <= '1';
    wait for 100 ps;
    -- bit 4
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 5
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 6
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 7
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 8
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 9
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 10
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 11
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 12
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 13
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 14
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 15
    s_new_bit <= '1';
    wait for 100 ps;
    -- bit 16
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 17
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 18
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 19
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 20
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 21
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 22
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 23
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 24
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 25
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 26
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 27
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 28
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 29
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 30
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 31
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 32
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 33
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 34
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 35
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 36
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 37
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 38
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 39
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 40
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 41
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 42
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 43
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 44
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 45
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 46
    s_new_bit <= '0';
    wait for 100 ps;
    -- bit 47
    s_new_bit <= '0';
    wait for 100 ps;
    -- final state
    s_enable <= '0';
    s_new_bit <= '0';
    wait for 100 ps;
    report "0x" & to_hstring(s_crc32) & " (should be 0xCBCC4F7D)";
    wait for 75 ps;
    finish;
  end process;
end stimulus;
