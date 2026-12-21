//
// Tomás Oliveira e Silva,  December 2026
//
// Arquiteturas de Alto Desempenho 2026/2027
//
// computation of a 32-bit cyclic redundancy checksum that matches the output of the cksum program
//
// study also the code in cksum_8_bits_at_a_time.c
//
// the crc (divisor) polynomial is
//   P(x) = x^32+x^26+x^23+x^22+x^16+x^12+x^11+x^10+x^8+x^7+x^5+x^4+x^2+x+1
// that can be expressed in binary (with one bit per coefficient)
//   P = [1] 0000 0100 1100 0001 0001 1101 1011 0111
//

#include <stdio.h>
#include <stdlib.h>

//
// the 32-bit cyclic redundancy checksum is computed in the following way
// 1. the bits of the input file are used to specify the polynomial
//
//


//
// VHDL testbench generation (conditional compilation)
//

#ifndef DO_VHDL_TESTBENCH
# define DO_VHDL_TESTBENCH  1
#endif

#if DO_VHDL_TESTBENCH > 0

static int vhdl_file_number = 0;
static char vhdl_file_name[64];
static FILE *vhdl_fp;
static int vhdl_n_bits;

static void do_vhdl_begin()
{
  sprintf(vhdl_file_name,"tb_%d.vhd",vhdl_file_number);
  vhdl_fp = fopen(vhdl_file_name,"wb");
  if(vhdl_fp == NULL)
    fprintf(stderr,"WARINIG: unable to create file %s\n",vhdl_file_name);
  else
  {
    fprintf(vhdl_fp,"--\n");
    fprintf(vhdl_fp,"-- testbench for the 32-bit CRC computed 1 bit at a time\n");
    fprintf(vhdl_fp,"--\n");
    fprintf(vhdl_fp,"library IEEE;\n");
    fprintf(vhdl_fp,"use IEEE.std_logic_1164.all;\n");
    fprintf(vhdl_fp,"use std.env.finish;\n");
    fprintf(vhdl_fp,"\n");
    fprintf(vhdl_fp,"entity crc_tb is\n");
    fprintf(vhdl_fp,"end crc_tb;\n");
    fprintf(vhdl_fp,"\n");
    fprintf(vhdl_fp,"architecture stimulus of crc_tb is\n");
    fprintf(vhdl_fp,"  signal s_clock   : std_logic;\n");
    fprintf(vhdl_fp,"  signal s_reset   : std_logic;\n");
    fprintf(vhdl_fp,"  signal s_enable  : std_logic;\n");
    fprintf(vhdl_fp,"  signal s_new_bit : std_logic;\n");
    fprintf(vhdl_fp,"  signal s_crc32   : std_logic_vector(31 downto 0);\n");
    fprintf(vhdl_fp,"begin\n");
    fprintf(vhdl_fp,"  uut : entity work.crc32_1_bit_at_a_time(behavioral)\n");
    fprintf(vhdl_fp,"               port map(clock   => s_clock,\n");
    fprintf(vhdl_fp,"                        reset   => s_reset,\n");
    fprintf(vhdl_fp,"                        enable  => s_enable,\n");
    fprintf(vhdl_fp,"                        new_bit => s_new_bit,\n");
    fprintf(vhdl_fp,"                        crc32   => s_crc32);\n");
    fprintf(vhdl_fp,"  --\n");
    fprintf(vhdl_fp,"  -- clock with a period of 100ps, with up transitions at 50ps, 150ps, ...\n");
    fprintf(vhdl_fp,"  --\n");
    fprintf(vhdl_fp,"  clock : process\n");
    fprintf(vhdl_fp,"  begin\n");
    fprintf(vhdl_fp,"    s_clock <= '0';\n");
    fprintf(vhdl_fp,"    wait for 50 ps;\n");
    fprintf(vhdl_fp,"    s_clock <= '1';\n");
    fprintf(vhdl_fp,"    wait for 50 ps;\n");
    fprintf(vhdl_fp,"  end process;\n");
    fprintf(vhdl_fp,"  --\n");
    fprintf(vhdl_fp,"  -- bit inputs\n");
    fprintf(vhdl_fp,"  --\n");
    fprintf(vhdl_fp,"  bit_inputs : process\n");
    fprintf(vhdl_fp,"  begin\n");
    fprintf(vhdl_fp,"    -- reset\n");
    fprintf(vhdl_fp,"    s_reset <= '1';\n");
    fprintf(vhdl_fp,"    s_enable <= '0';\n");
    fprintf(vhdl_fp,"    s_new_bit <= 'U';\n");
    fprintf(vhdl_fp,"    wait for 125 ps; -- s_new_bit will change at 125ps, 225ps, ...\n");
    fprintf(vhdl_fp,"    s_reset <= '0';\n");
    fprintf(vhdl_fp,"    s_enable <= '1';\n");
    vhdl_n_bits = 0;
    vhdl_file_number++;
  }
}

static void do_vhdl_bit(int bit)
{
  if(vhdl_fp != NULL)
  {
    fprintf(vhdl_fp,"    -- bit %d\n",vhdl_n_bits++);
    fprintf(vhdl_fp,"    s_new_bit <= '%d';\n",bit);
    fprintf(vhdl_fp,"    wait for 100 ps;\n");
  }
}

static void do_vhdl_end(unsigned int crc)
{
  if(vhdl_fp != NULL)
  {
    fprintf(vhdl_fp,"    -- final state\n");
    fprintf(vhdl_fp,"    s_enable <= '0';\n");
    fprintf(vhdl_fp,"    s_new_bit <= '0';\n");
    fprintf(vhdl_fp,"    wait for 100 ps;\n");
    fprintf(vhdl_fp,"    report \"0x\" & to_hstring(s_crc32) & \" (should be 0x%08X)\";\n",crc);
    fprintf(vhdl_fp,"    wait for 75 ps;\n");
    fprintf(vhdl_fp,"    finish;\n");
    fprintf(vhdl_fp,"  end process;\n");
    fprintf(vhdl_fp,"end stimulus;\n");
    fclose(vhdl_fp);
    vhdl_fp = NULL;
    fprintf(stderr,"run the following commands to simulate this:\n");
    fprintf(stderr,"\e[32m");
    fprintf(stderr,"  rm -f work-*.cf tb.vcd\n");
    fprintf(stderr,"  ghdl -i --std=08 crc32_1_bit_at_a_time.vhd %s\n",vhdl_file_name);
    fprintf(stderr,"  ghdl -m --std=08 crc_tb\n");
    fprintf(stderr,"  ghdl -r --std=08 crc_tb --vcd=tb.vcd\n");
    fprintf(stderr,"  (optional) gtkwave tb.vcd\n");
    fprintf(stderr,"\e[0m");
  }
}
#endif

//
// the shift register --- the part that has to be done in VHDL
//

static int Q[32];

static void init_shift_register(void)
{ // initial state: all zeros
  for(int i = 0;i < 32;i++)
    Q[i] = 0;
}

static void shift_and_add(int new_bit)
{ // shift-in the new bit (this corresponds to a multiplication by x, followed by the addition of new_bit)
#if DO_VHDL_TESTBENCH > 0
  do_vhdl_bit(new_bit);
#endif
  int bit_out = Q[31];
  for(int i = 31;i > 0;i--)
    Q[i] = Q[i - 1];
  Q[0] = new_bit;
  if(bit_out == 1)
  { // the multiplication by x produced a polynomial with a x^32 term: subtract P(x)
    Q[26] ^= 1; // this can, and should be, Q[26] ^= bit_out, thus avoiding the if
    Q[23] ^= 1; // this can, and should be, Q[23] ^= bit_out, thus avoiding the if
    Q[22] ^= 1; // this can, and should be, Q[22] ^= bit_out, thus avoiding the if
    Q[16] ^= 1; // this can, and should be, Q[16] ^= bit_out, thus avoiding the if
    Q[12] ^= 1; // this can, and should be, Q[12] ^= bit_out, thus avoiding the if
    Q[11] ^= 1; // this can, and should be, Q[11] ^= bit_out, thus avoiding the if
    Q[10] ^= 1; // this can, and should be, Q[10] ^= bit_out, thus avoiding the if
    Q[ 8] ^= 1; // this can, and should be, Q[ 8] ^= bit_out, thus avoiding the if
    Q[ 7] ^= 1; // this can, and should be, Q[ 7] ^= bit_out, thus avoiding the if
    Q[ 5] ^= 1; // this can, and should be, Q[ 5] ^= bit_out, thus avoiding the if
    Q[ 4] ^= 1; // this can, and should be, Q[ 4] ^= bit_out, thus avoiding the if
    Q[ 2] ^= 1; // this can, and should be, Q[ 2] ^= bit_out, thus avoiding the if
    Q[ 1] ^= 1; // this can, and should be, Q[ 1] ^= bit_out, thus avoiding the if
    Q[ 0] ^= 1; // this can, and should be, Q[ 0] ^= bit_out, thus avoiding the if
  }
  // actually, on a clock transition
  //   Q[31] = Q[30]
  //   ...
  //   Q[26] = Q[25] ^ bit_out
  // is what you should do in VHDL
}

//
// compute checksum --- the part that has to be done in the testbench
//

static unsigned int compute_crc(const unsigned char *data,size_t data_size)
{
  unsigned int c;     // the next byte to process

  init_shift_register();
  // do it one byte at a time, starting with the last byte of the file
  for(size_t i = data_size;i > (size_t)0;--i)
  {
    c = (unsigned int)(*data++);
    for(int j = 7;j >= 0;j--)
      shift_and_add((c >> j) & 1);
  }
  // add extra byte(s) encoding the file size
  while(data_size != (size_t)0)
  {
    c = (unsigned int)data_size & 0xFFu;
    for(int j = 7;j >= 0;j--)
      shift_and_add((c >> j) & 1);
    data_size >>= 8;
  }
  // feed 32 zeros
  for(int j = 0;j < 32;j++)
    shift_and_add(0u);
  // return the negated remainder
  unsigned int s = 0u;
  for(int j = 0u;j < 32;j++)
    s += Q[j] << j;
  return ~s;
}


//
// driver program
//

int main(int argc,char **argv)
{
  for(int i = 1;i < argc;i++)
  {
    FILE *fp = fopen(argv[i],"rb");
    if(fp == NULL)
    {
      fprintf(stderr,"unable to open file %s\n",argv[i]);
      return 1;
    }
    if(fseek(fp,0L,SEEK_END) != 0)
    {
      fclose(fp);
      fprintf(stderr,"unable to go the the end of the file %s\n",argv[i]);
      return 1;
    }
    size_t data_size = (size_t)ftell(fp);
    unsigned char *data = (unsigned char *)malloc(data_size);
    if(data_size > (size_t)0 && data == NULL)
    {
      fclose(fp);
      fprintf(stderr,"unable to allocate memory\n");
      return 1;
    }
    rewind(fp);
#if DO_VHDL_TESTBENCH > 0
    do_vhdl_begin();
#endif
    if(data_size > (size_t)0 && fread((void *)data,sizeof(unsigned char),data_size,fp) != data_size)
    {
      fclose(fp);
      free(data);
      fprintf(stderr,"unable to read all of the file %s\n",argv[i]);
      return 1;
    }
    fclose(fp);
    unsigned int crc = compute_crc((const unsigned char *)data,data_size);
    free(data);
    printf("%u %zu %s -- 0x%08X\n",crc,data_size,argv[i],crc);
#if DO_VHDL_TESTBENCH > 0
    do_vhdl_end(crc);
#endif
  }
  return 0;
}
