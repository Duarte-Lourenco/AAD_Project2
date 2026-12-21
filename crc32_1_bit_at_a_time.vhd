--
-- Arquiteturas de Alto Desempenho 2026/2027 -- second practical assignment (AAD_A2)
--
-- 32-bit cyclic redundancy check (the one of the cksum program) computed ONE BIT AT A TIME
--
-- The circuit follows the block diagram of the assignment (a "tweaked" shift register, also known as
-- a Galois linear feedback shift register):
--
--   * 32 D flip-flops; Q(i) holds the coefficient of x^i of the current remainder R(x)
--   * on each active clock edge (with enable = '1') the remainder is multiplied by x (shift towards the
--     most significant bit) and the new bit b is added at x^0, i.e., the unreduced remainder is x*R(x)+b
--   * the bit that leaves the register, Q(31), is the coefficient of x^32 of x*R(x)+b; when it is 1 we
--     have to subtract (xor) P(x), so there is one xor gate in front of every flip-flop i for which
--     P(x) - x^32 has a non-zero coefficient of x^i
--
--   P(x) = x^32+x^26+x^23+x^22+x^16+x^12+x^11+x^10+x^8+x^7+x^5+x^4+x^2+x+1
--   P(x) - x^32 = 0000 0100 1100 0001 0001 1101 1011 0111 = 0x04C11DB7  (14 non-zero coefficients)
--
--   D(0) = new_bit xor Q(31)
--   D(i) = Q(i-1)  xor Q(31)   for i in {1,2,4,5,7,8,10,11,12,16,22,23,26}
--   D(i) = Q(i-1)              for all other i
--
--   so the circuit has 32 D flip-flops and 14 xor gates (plus the 32 inverters of the output)
--
-- The cksum program outputs the complement (all bits negated) of the remainder, so crc32 = not Q.
-- After reset Q = 0, so crc32 = 0xFFFFFFFF (which is the cksum of an empty file).
--

library IEEE;
use IEEE.std_logic_1164.all;

--
-- D flip-flop with asynchronous reset (active high) and clock enable
--

entity crc_d_flip_flop is
  port(clock  : in  std_logic;
       reset  : in  std_logic;  -- asynchronous reset, active high (q becomes '0')
       enable : in  std_logic;  -- when '0', the flip-flop keeps its state
       d      : in  std_logic;
       q      : out std_logic);
end crc_d_flip_flop;

architecture behavioral of crc_d_flip_flop is
begin
  process(clock,reset)
  begin
    if reset = '1' then
      q <= '0';
    elsif rising_edge(clock) then
      if enable = '1' then
        q <= d;
      end if;
    end if;
  end process;
end behavioral;


library IEEE;
use IEEE.std_logic_1164.all;

--
-- the CRC circuit (entity specified in the assignment)
--

entity crc32_1_bit_at_a_time is
  port(clock   : in  std_logic;
       reset   : in  std_logic;
       enable  : in  std_logic;
       new_bit : in  std_logic;
       crc32   : out std_logic_vector(31 downto 0));
end crc32_1_bit_at_a_time;

architecture behavioral of crc32_1_bit_at_a_time is
  -- coefficients of P(x) - x^32 (bit i holds the coefficient of x^i); a '1' means "there is an xor gate here"
  constant crc_poly : std_logic_vector(31 downto 0) := x"04C11DB7";
  signal q        : std_logic_vector(31 downto 0); -- flip-flop outputs (the current remainder)
  signal d        : std_logic_vector(31 downto 0); -- flip-flop inputs (the next remainder)
  signal shifted  : std_logic_vector(31 downto 0); -- x*R(x)+b without the x^32 term (left shift, new bit at x^0)
  signal feedback : std_logic;                     -- coefficient of x^32 of x*R(x)+b (the bit that leaves)
begin
  feedback <= q(31);
  shifted  <= q(30 downto 0) & new_bit;

  stage : for i in 0 to 31 generate
    -- input of flip-flop i: with or without an xor gate, according to the coefficient of x^i of P(x)
    tap : if crc_poly(i) = '1' generate
      d(i) <= shifted(i) xor feedback;
    else generate
      d(i) <= shifted(i);
    end generate tap;
    -- flip-flop i (holds the coefficient of x^i)
    ff : entity work.crc_d_flip_flop(behavioral)
         port map(clock  => clock,
                  reset  => reset,
                  enable => enable,
                  d      => d(i),
                  q      => q(i));
  end generate stage;

  crc32 <= not q;
end behavioral;
