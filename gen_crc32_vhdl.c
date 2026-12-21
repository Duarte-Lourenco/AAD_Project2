//
// Arquiteturas de Alto Desempenho 2026/2027 -- second practical assignment (AAD_A2)
//
// generator of the VHDL code fragments used by the "8 bits at a time" circuits
//
// everything is derived from the CRC polynomial alone
//   P(x) = x^32+x^26+x^23+x^22+x^16+x^12+x^11+x^10+x^8+x^7+x^5+x^4+x^2+x+1
//   P(x) - x^32 = 0x04C11DB7 (bit i holds the coefficient of x^i)
//
// usage:
//   ./gen_crc32_vhdl rom      -- prints the 256 constants of the 256x32 ROM (VHDL syntax)
//   ./gen_crc32_vhdl xor      -- prints the xor equations that replace the ROM (VHDL syntax)
//   ./gen_crc32_vhdl check    -- checks the table against the one of cksum_8_bits_at_a_time.c (via linearity)
//
// how the ROM is replaced by logic
//   crc_table[a] is the remainder of a(x)*x^32 divided by P(x), where a(x) is the polynomial whose
//   coefficients are the 8 bits of a. Computing a remainder modulo 2 is a LINEAR operation, so
//     crc_table[a] = a_0*crc_table[1] xor a_1*crc_table[2] xor ... xor a_7*crc_table[128]
//   Looking at bit j of this expression, we get
//     crc_table[a](j) = xor of all a_k such that bit j of crc_table[1 << k] is 1
//   i.e., each of the 32 output bits is the parity (xor) of a fixed subset of the 8 address bits.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CRC32_POLY 0x04C11DB7u

//
// remainder of (a(x) * x^32) mod P(x), computed one bit at a time
// (exactly what the 1 bit at a time circuit does when fed with the 8 bits of a followed by 32 zeros,
// which is the same as starting with a in the 8 most significant bits and shifting 8 times)
//

static unsigned int table_entry(unsigned int a)
{
  unsigned int s = a << 24;
  for(int i = 0;i < 8;i++)
    s = (s & 0x80000000u) ? (s << 1) ^ CRC32_POLY : (s << 1);
  return s;
}

static void print_rom(void)
{
  for(unsigned int a = 0u;a < 256u;a++)
    printf("%sx\"%08X\"%s",(a % 8u == 0u) ? "    " : "",table_entry(a),(a == 255u) ? "\n" : (a % 8u == 7u) ? ",\n" : ",");
}

static void print_xor_equations(void)
{
  int n_xor = 0;
  for(int j = 0;j < 32;j++)
  {
    int first = 1;
    printf("  data(%2d) <= ",j);
    for(int k = 0;k < 8;k++)
      if((table_entry(1u << k) >> j) & 1u)
      {
        printf("%sa(%d)",first ? "" : " xor ",k);
        if(!first)
          n_xor++;
        first = 0;
      }
    printf(";\n");
  }
  printf("-- total number of 2-input xor gates: %d\n",n_xor);
}

static int check(void)
{
  // linearity check: every entry must be the xor of the 8 "basis" entries selected by its index bits
  for(unsigned int a = 0u;a < 256u;a++)
  {
    unsigned int v = 0u;
    for(int k = 0;k < 8;k++)
      if((a >> k) & 1u)
        v ^= table_entry(1u << k);
    if(v != table_entry(a))
    {
      printf("linearity check failed for a=%u\n",a);
      return 1;
    }
  }
  // a few entries copied from cksum_8_bits_at_a_time.c
  if(table_entry(1u) != 0x04C11DB7u || table_entry(64u) != 0x34867077u || table_entry(128u) != 0x690CE0EEu || table_entry(255u) != 0xB1F740B4u)
  {
    printf("table mismatch\n");
    return 1;
  }
  printf("ok\n");
  return 0;
}

int main(int argc,char **argv)
{
  if(argc == 2 && strcmp(argv[1],"rom") == 0)
    print_rom();
  else if(argc == 2 && strcmp(argv[1],"xor") == 0)
    print_xor_equations();
  else if(argc == 2 && strcmp(argv[1],"check") == 0)
    return check();
  else
  {
    fprintf(stderr,"usage: %s rom|xor|check\n",argv[0]);
    return 1;
  }
  return 0;
}
