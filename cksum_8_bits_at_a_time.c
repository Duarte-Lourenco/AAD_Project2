//
// Tomás Oliveira e Silva,  December 2026
//
// Arquiteturas de Alto Desempenho 2026/2027
//
// computation of a 32-bit cyclic redundancy checksum that matches the output of the cksum program
//
// code based on the reference implementation at
//   https://pubs.opengroup.org/onlinepubs/009696599/utilities/cksum.html
// heavily modified by Tomás Oliveira e Silva on December 2026
//
// AAD_A2: VHDL testbench generation added (when DO_VHDL_TESTBENCH is 1, the program writes, for each file,
// a self-checking testbench tb8_N.vhd for the crc32_8_bits_at_a_time and crc32_8_bits_at_a_time_no_rom circuits)
//
// study also the code in cksum_1_bit_at_a_time.c
//
// the crc (divisor) polynomial is
//   P(x) = x^32+x^26+x^23+x^22+x^16+x^12+x^11+x^10+x^8+x^7+x^5+x^4+x^2+x+1
// that can be expressed in binary (with one bit per coefficient)
//   P = [1] 0000 0100 1100 0001 0001 1101 1011 0111 = 0x04C11DB7
//
// pari-gp code to prove that x is a primitive element in the model of the GF(2^32) finite field being used (modulo 2 and modulo P(x))
//   x=ffgen(Mod(x^32+x^26+x^23+x^22+x^16+x^12+x^11+x^10+x^8+x^7+x^5+x^4+x^2+x+1,2),'x);
//   period=2^32-1;   /* the prime factors of period are 3, 5, 17, 257, and 65537 */
//   x^(period/3)     /* this does not give 1  */
//   x^(period/5)     /* this does not give 1  */
//   x^(period/17)    /* this does not give 1  */
//   x^(period/257)   /* this does not give 1  */
//   x^(period/65537) /* this does not give 1  */
//   x^period         /* this gives 1 (had to) */
// so, multiplication by x generates a cycle of period 2^32-1, which is the maximum possible period
//

#include <stdio.h>
#include <stdlib.h>

//
// the 256-byte table used to deal with 8 bits at a time
//
// we have
//
//   crc_table[1 << 0] = 0x04C11DB7 --- 0000 0100 1100 0001 0001 1101 1011 0111 --- (P<<0)
//   crc_table[1 << 1] = 0x09823B6E --- 0000 1001 1000 0010 0011 1011 0110 1110 --- (P<<1)
//   crc_table[1 << 2] = 0x130476DC --- 0001 0011 0000 0100 0111 0110 1101 1100 --- (P<<2)
//   crc_table[1 << 3] = 0x2608EDB8 --- 0010 0110 0000 1000 1110 1101 1011 1000 --- (P<<3)
//   crc_table[1 << 4] = 0x4C11DB70 --- 0100 1100 0001 0001 1101 1011 0111 0000 --- (P<<4)
//   crc_table[1 << 5] = 0x9823B6E0 --- 1001 1000 0010 0011 1011 0110 1110 0000 --- (P<<5)
//   crc_table[1 << 6] = 0x34867077 --- 0011 0100 1000 0110 0111 0000 0111 0111 --- (P<<6) xor (P<<0)
//   crc_table[1 << 7] = 0x690CE0EE --- 0110 1001 0000 1100 1110 0000 1110 1110 --- (P<<7) xor (P<<1)
//
// the other entries are just xor combinations of these entries, according to the bits that are set in their indices
//

static const unsigned int crc_table[256] =
{
  0x00000000,0x04C11DB7,0x09823B6E,0x0D4326D9,0x130476DC,0x17C56B6B,0x1A864DB2,0x1E475005,
  0x2608EDB8,0x22C9F00F,0x2F8AD6D6,0x2B4BCB61,0x350C9B64,0x31CD86D3,0x3C8EA00A,0x384FBDBD,
  0x4C11DB70,0x48D0C6C7,0x4593E01E,0x4152FDA9,0x5F15ADAC,0x5BD4B01B,0x569796C2,0x52568B75,
  0x6A1936C8,0x6ED82B7F,0x639B0DA6,0x675A1011,0x791D4014,0x7DDC5DA3,0x709F7B7A,0x745E66CD,
  0x9823B6E0,0x9CE2AB57,0x91A18D8E,0x95609039,0x8B27C03C,0x8FE6DD8B,0x82A5FB52,0x8664E6E5,
  0xBE2B5B58,0xBAEA46EF,0xB7A96036,0xB3687D81,0xAD2F2D84,0xA9EE3033,0xA4AD16EA,0xA06C0B5D,
  0xD4326D90,0xD0F37027,0xDDB056FE,0xD9714B49,0xC7361B4C,0xC3F706FB,0xCEB42022,0xCA753D95,
  0xF23A8028,0xF6FB9D9F,0xFBB8BB46,0xFF79A6F1,0xE13EF6F4,0xE5FFEB43,0xE8BCCD9A,0xEC7DD02D,
  0x34867077,0x30476DC0,0x3D044B19,0x39C556AE,0x278206AB,0x23431B1C,0x2E003DC5,0x2AC12072,
  0x128E9DCF,0x164F8078,0x1B0CA6A1,0x1FCDBB16,0x018AEB13,0x054BF6A4,0x0808D07D,0x0CC9CDCA,
  0x7897AB07,0x7C56B6B0,0x71159069,0x75D48DDE,0x6B93DDDB,0x6F52C06C,0x6211E6B5,0x66D0FB02,
  0x5E9F46BF,0x5A5E5B08,0x571D7DD1,0x53DC6066,0x4D9B3063,0x495A2DD4,0x44190B0D,0x40D816BA,
  0xACA5C697,0xA864DB20,0xA527FDF9,0xA1E6E04E,0xBFA1B04B,0xBB60ADFC,0xB6238B25,0xB2E29692,
  0x8AAD2B2F,0x8E6C3698,0x832F1041,0x87EE0DF6,0x99A95DF3,0x9D684044,0x902B669D,0x94EA7B2A,
  0xE0B41DE7,0xE4750050,0xE9362689,0xEDF73B3E,0xF3B06B3B,0xF771768C,0xFA325055,0xFEF34DE2,
  0xC6BCF05F,0xC27DEDE8,0xCF3ECB31,0xCBFFD686,0xD5B88683,0xD1799B34,0xDC3ABDED,0xD8FBA05A,
  0x690CE0EE,0x6DCDFD59,0x608EDB80,0x644FC637,0x7A089632,0x7EC98B85,0x738AAD5C,0x774BB0EB,
  0x4F040D56,0x4BC510E1,0x46863638,0x42472B8F,0x5C007B8A,0x58C1663D,0x558240E4,0x51435D53,
  0x251D3B9E,0x21DC2629,0x2C9F00F0,0x285E1D47,0x36194D42,0x32D850F5,0x3F9B762C,0x3B5A6B9B,
  0x0315D626,0x07D4CB91,0x0A97ED48,0x0E56F0FF,0x1011A0FA,0x14D0BD4D,0x19939B94,0x1D528623,
  0xF12F560E,0xF5EE4BB9,0xF8AD6D60,0xFC6C70D7,0xE22B20D2,0xE6EA3D65,0xEBA91BBC,0xEF68060B,
  0xD727BBB6,0xD3E6A601,0xDEA580D8,0xDA649D6F,0xC423CD6A,0xC0E2D0DD,0xCDA1F604,0xC960EBB3,
  0xBD3E8D7E,0xB9FF90C9,0xB4BCB610,0xB07DABA7,0xAE3AFBA2,0xAAFBE615,0xA7B8C0CC,0xA379DD7B,
  0x9B3660C6,0x9FF77D71,0x92B45BA8,0x9675461F,0x8832161A,0x8CF30BAD,0x81B02D74,0x857130C3,
  0x5D8A9099,0x594B8D2E,0x5408ABF7,0x50C9B640,0x4E8EE645,0x4A4FFBF2,0x470CDD2B,0x43CDC09C,
  0x7B827D21,0x7F436096,0x7200464F,0x76C15BF8,0x68860BFD,0x6C47164A,0x61043093,0x65C52D24,
  0x119B4BE9,0x155A565E,0x18197087,0x1CD86D30,0x029F3D35,0x065E2082,0x0B1D065B,0x0FDC1BEC,
  0x3793A651,0x3352BBE6,0x3E119D3F,0x3AD08088,0x2497D08D,0x2056CD3A,0x2D15EBE3,0x29D4F654,
  0xC5A92679,0xC1683BCE,0xCC2B1D17,0xC8EA00A0,0xD6AD50A5,0xD26C4D12,0xDF2F6BCB,0xDBEE767C,
  0xE3A1CBC1,0xE760D676,0xEA23F0AF,0xEEE2ED18,0xF0A5BD1D,0xF464A0AA,0xF9278673,0xFDE69BC4,
  0x89B8FD09,0x8D79E0BE,0x803AC667,0x84FBDBD0,0x9ABC8BD5,0x9E7D9662,0x933EB0BB,0x97FFAD0C,
  0xAFB010B1,0xAB710D06,0xA6322BDF,0xA2F33668,0xBCB4666D,0xB8757BDA,0xB5365D03,0xB1F740B4
};


//
// VHDL testbench generation (conditional compilation)
//
// the generated testbench feeds one byte per clock cycle (the same timing as the testbench of the 1 bit at a
// time circuit) and, after each clock cycle, checks the output of the circuit against the value computed by
// this program; at the end it reports the final CRC, and PASS or FAIL
//
// the generic use_rom of the testbench selects the circuit being simulated:
//   true  (default) -> crc32_8_bits_at_a_time        (with a 256x32 ROM)
//   false           -> crc32_8_bits_at_a_time_no_rom (ROM replaced by xor gates)
//

#ifndef DO_VHDL_TESTBENCH
# define DO_VHDL_TESTBENCH  1
#endif

#if DO_VHDL_TESTBENCH > 0

static int vhdl_file_number = 0;
static char vhdl_file_name[64];
static FILE *vhdl_fp;
static int vhdl_n_bytes;

static void do_vhdl_begin(const char *data_file_name,size_t data_size)
{
  sprintf(vhdl_file_name,"tb8_%d.vhd",vhdl_file_number);
  vhdl_fp = fopen(vhdl_file_name,"wb");
  if(vhdl_fp == NULL)
    fprintf(stderr,"WARNING: unable to create file %s\n",vhdl_file_name);
  else
  {
    fprintf(vhdl_fp,"--\n");
    fprintf(vhdl_fp,"-- testbench for the 32-bit CRC computed 8 bits (one byte) at a time\n");
    fprintf(vhdl_fp,"-- (generated by cksum_8_bits_at_a_time for the file %s, with %zu bytes)\n",data_file_name,data_size);
    fprintf(vhdl_fp,"--\n");
    fprintf(vhdl_fp,"-- generic use_rom: true  -> simulate crc32_8_bits_at_a_time        (with a 256x32 ROM)\n");
    fprintf(vhdl_fp,"--                  false -> simulate crc32_8_bits_at_a_time_no_rom (ROM replaced by xor gates)\n");
    fprintf(vhdl_fp,"--\n");
    fprintf(vhdl_fp,"library IEEE;\n");
    fprintf(vhdl_fp,"use IEEE.std_logic_1164.all;\n");
    fprintf(vhdl_fp,"use std.env.finish;\n");
    fprintf(vhdl_fp,"\n");
    fprintf(vhdl_fp,"entity crc8_tb is\n");
    fprintf(vhdl_fp,"  generic(use_rom : boolean := true);\n");
    fprintf(vhdl_fp,"end crc8_tb;\n");
    fprintf(vhdl_fp,"\n");
    fprintf(vhdl_fp,"architecture stimulus of crc8_tb is\n");
    fprintf(vhdl_fp,"  signal s_clock    : std_logic;\n");
    fprintf(vhdl_fp,"  signal s_reset    : std_logic;\n");
    fprintf(vhdl_fp,"  signal s_enable   : std_logic;\n");
    fprintf(vhdl_fp,"  signal s_new_byte : std_logic_vector(7 downto 0);\n");
    fprintf(vhdl_fp,"  signal s_crc32    : std_logic_vector(31 downto 0);\n");
    fprintf(vhdl_fp,"begin\n");
    fprintf(vhdl_fp,"  -- (two if generate statements are used instead of if ... else generate, because GHDL 4.1 crashes\n");
    fprintf(vhdl_fp,"  --  when it writes a vcd file of a design whose else generate branch was selected)\n");
    fprintf(vhdl_fp,"  uut_with_rom : if use_rom generate\n");
    fprintf(vhdl_fp,"    uut : entity work.crc32_8_bits_at_a_time(behavioral)\n");
    fprintf(vhdl_fp,"                port map(clock    => s_clock,\n");
    fprintf(vhdl_fp,"                         reset    => s_reset,\n");
    fprintf(vhdl_fp,"                         enable   => s_enable,\n");
    fprintf(vhdl_fp,"                         new_byte => s_new_byte,\n");
    fprintf(vhdl_fp,"                         crc32    => s_crc32);\n");
    fprintf(vhdl_fp,"  end generate uut_with_rom;\n");
    fprintf(vhdl_fp,"  uut_without_rom : if not use_rom generate\n");
    fprintf(vhdl_fp,"    uut : entity work.crc32_8_bits_at_a_time_no_rom(behavioral)\n");
    fprintf(vhdl_fp,"                port map(clock    => s_clock,\n");
    fprintf(vhdl_fp,"                         reset    => s_reset,\n");
    fprintf(vhdl_fp,"                         enable   => s_enable,\n");
    fprintf(vhdl_fp,"                         new_byte => s_new_byte,\n");
    fprintf(vhdl_fp,"                         crc32    => s_crc32);\n");
    fprintf(vhdl_fp,"  end generate uut_without_rom;\n");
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
    fprintf(vhdl_fp,"  -- byte inputs\n");
    fprintf(vhdl_fp,"  --\n");
    fprintf(vhdl_fp,"  byte_inputs : process\n");
    fprintf(vhdl_fp,"    variable n_bytes : natural := 0;\n");
    fprintf(vhdl_fp,"    variable errors  : natural := 0;\n");
    fprintf(vhdl_fp,"    -- feed one byte; one clock cycle later check the output of the circuit (should be ~s)\n");
    fprintf(vhdl_fp,"    procedure feed(constant b : in std_logic_vector(7 downto 0);constant expected : in std_logic_vector(31 downto 0)) is\n");
    fprintf(vhdl_fp,"    begin\n");
    fprintf(vhdl_fp,"      s_new_byte <= b;\n");
    fprintf(vhdl_fp,"      wait for 100 ps;\n");
    fprintf(vhdl_fp,"      if s_crc32 /= expected then\n");
    fprintf(vhdl_fp,"        report \"after byte \" & integer'image(n_bytes) & \": 0x\" & to_hstring(s_crc32) & \" (should be 0x\" & to_hstring(expected) & \")\" severity error;\n");
    fprintf(vhdl_fp,"        errors := errors + 1;\n");
    fprintf(vhdl_fp,"      end if;\n");
    fprintf(vhdl_fp,"      n_bytes := n_bytes + 1;\n");
    fprintf(vhdl_fp,"    end procedure;\n");
    fprintf(vhdl_fp,"  begin\n");
    fprintf(vhdl_fp,"    -- reset\n");
    fprintf(vhdl_fp,"    s_reset <= '1';\n");
    fprintf(vhdl_fp,"    s_enable <= '0';\n");
    fprintf(vhdl_fp,"    s_new_byte <= (others => 'U');\n");
    fprintf(vhdl_fp,"    wait for 125 ps; -- s_new_byte will change at 125ps, 225ps, ...\n");
    fprintf(vhdl_fp,"    s_reset <= '0';\n");
    fprintf(vhdl_fp,"    s_enable <= '1';\n");
    vhdl_n_bytes = 0;
    vhdl_file_number++;
  }
}

static void do_vhdl_byte(unsigned int c,unsigned int s,int is_size_byte)
{
  if(vhdl_fp != NULL)
  {
    fprintf(vhdl_fp,"    feed(x\"%02X\",x\"%08X\"); -- byte %d%s\n",c & 0xFFu,~s,vhdl_n_bytes++,is_size_byte ? " (file size)" : "");
  }
}

static void do_vhdl_end(unsigned int crc)
{
  if(vhdl_fp != NULL)
  {
    fprintf(vhdl_fp,"    -- final state\n");
    fprintf(vhdl_fp,"    s_enable <= '0';\n");
    fprintf(vhdl_fp,"    s_new_byte <= x\"00\";\n");
    fprintf(vhdl_fp,"    wait for 100 ps;\n");
    fprintf(vhdl_fp,"    report \"0x\" & to_hstring(s_crc32) & \" (should be 0x%08X)\";\n",crc);
    fprintf(vhdl_fp,"    if errors = 0 and s_crc32 = x\"%08X\" then\n",crc);
    fprintf(vhdl_fp,"      report \"PASS (\" & integer'image(n_bytes) & \" bytes, all intermediate values correct)\";\n");
    fprintf(vhdl_fp,"    else\n");
    fprintf(vhdl_fp,"      report \"FAIL (\" & integer'image(errors) & \" wrong intermediate values)\" severity error;\n");
    fprintf(vhdl_fp,"    end if;\n");
    fprintf(vhdl_fp,"    wait for 75 ps;\n");
    fprintf(vhdl_fp,"    finish;\n");
    fprintf(vhdl_fp,"  end process;\n");
    fprintf(vhdl_fp,"end stimulus;\n");
    fclose(vhdl_fp);
    vhdl_fp = NULL;
    fprintf(stderr,"run the following commands to simulate this:\n");
    fprintf(stderr,"\e[32m");
    fprintf(stderr,"  rm -f work-*.cf tb8.vcd\n");
    fprintf(stderr,"  ghdl -i --std=08 crc32_8_bits_at_a_time.vhd crc32_8_bits_at_a_time_no_rom.vhd %s\n",vhdl_file_name);
    fprintf(stderr,"  ghdl -m --std=08 crc8_tb\n");
    fprintf(stderr,"  ghdl -r --std=08 crc8_tb --vcd=tb8.vcd                     (with the ROM)\n");
    fprintf(stderr,"  ghdl -r --std=08 crc8_tb -guse_rom=false --vcd=tb8.vcd     (without the ROM)\n");
    fprintf(stderr,"  (optional) gtkwave tb8.vcd\n");
    fprintf(stderr,"\e[0m");
  }
}
#endif


//
// compute checksum
//

static unsigned int compute_crc(const unsigned char *data,size_t data_size)
{
  unsigned int s = 0; // the remainder
  unsigned int c;     // the next byte to process

  // do it one byte at a time, starting with the last byte of the file
  //
  // because the exclusive or with c is performed in the computation of index to the
  // crc_table, bit 0 of the data (the least significant bit of data[0]) is actually
  // associated with the term x^32 and not x^0. In particular, if data_size=1 and
  // data[0]=1, at the end of the loop we have s=P, which is the remainder of
  // x^32 mod P(x)
  //
  // The computation of each new byte amount to multiply the previous remainder by
  // x^8 (the << 8 shift handles part of that), adding the polynomial associated
  // with the new byte, and them computing an updated remainder
  //
  // the end result (in s) is the remainder of the division of
  //   bit_0*x^32+bit_1*x^33+...
  // by P(x). Note that
  //   bit_0 is the least significant bit of data[data_size-1]
  //   bit_8 is the least significant bit of data[data_size-2]
  //   and so on
  // this means that when doing things one bit at a time, we feed the bits starting
  // with the most significant bit of data[0], and so so, and at the very end we
  // feed 32 zeros bits (to deal with the fast that bit_0 is associated with x^32
  // and not x^0)
  //
  for(size_t i = data_size;i > (size_t)0;--i)
  {
    c = (unsigned int)(*data++);
    s = (s << 8) ^ crc_table[(s >> 24) ^ c]; // the VHDL entity does this, the rest is in the testbench
#if DO_VHDL_TESTBENCH > 0
    do_vhdl_byte(c,s,0);
#endif
  }
  // add extra byte(s) encoding the file size
  while(data_size != (size_t)0)
  {
    c = (unsigned int)data_size & 0xFFu;
    data_size >>= 8;
    s = (s << 8) ^ crc_table[(s >> 24) ^ c]; // the VHDL entity does this, the rest is in the testbench
#if DO_VHDL_TESTBENCH > 0
    do_vhdl_byte(c,s,1);
#endif
  }
  // return the negated remainder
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
    do_vhdl_begin(argv[i],data_size);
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
