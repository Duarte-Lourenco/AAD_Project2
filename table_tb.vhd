--
-- Arquiteturas de Alto Desempenho 2026/2027 -- second practical assignment (AAD_A2)
--
-- exhaustive testbench: checks that the xor gates of crc32_xor_table produce exactly the same output as the
-- 256x32 ROM (crc32_rom), for all 256 addresses
--
-- both are also compared with a third, independent, reference: a function that computes
-- a(x) * x^32 mod P(x) one bit at a time (the same computation done by the 1 bit at a time circuit)
--

library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;
use std.env.finish;

entity table_tb is
end table_tb;

architecture stimulus of table_tb is
  signal s_address  : std_logic_vector(7 downto 0);
  signal s_rom_data : std_logic_vector(31 downto 0);
  signal s_xor_data : std_logic_vector(31 downto 0);

  -- a(x) * x^32 mod P(x), one bit at a time
  function bitwise_reference(a : std_logic_vector(7 downto 0)) return std_logic_vector is
    constant crc_poly : std_logic_vector(31 downto 0) := x"04C11DB7";
    variable r        : std_logic_vector(31 downto 0) := a & x"000000";
  begin
    for i in 1 to 8 loop
      if r(31) = '1' then
        r := (r(30 downto 0) & '0') xor crc_poly;
      else
        r := r(30 downto 0) & '0';
      end if;
    end loop;
    return r;
  end function;
begin
  rom : entity work.crc32_rom(behavioral)
        port map(address => s_address,
                 data    => s_rom_data);

  xor_table : entity work.crc32_xor_table(behavioral)
              port map(address => s_address,
                       data    => s_xor_data);

  test : process
    variable errors : natural := 0;
  begin
    for i in 0 to 255 loop
      s_address <= std_logic_vector(to_unsigned(i,8));
      wait for 100 ps;
      if s_rom_data /= s_xor_data or s_rom_data /= bitwise_reference(s_address) then
        report "mismatch at address " & integer'image(i) & ": rom=0x" & to_hstring(s_rom_data) &
               " xor=0x" & to_hstring(s_xor_data) & " reference=0x" & to_hstring(bitwise_reference(s_address)) severity error;
        errors := errors + 1;
      end if;
    end loop;
    if errors = 0 then
      report "PASS: the xor gates and the ROM agree on all 256 addresses";
    else
      report "FAIL: " & integer'image(errors) & " mismatches" severity error;
    end if;
    finish;
  end process;
end stimulus;
