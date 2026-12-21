#
# Tomás Oliveira e Silva,  December 2026
#
# Arquiteturas de Alto Desempenho 2026/2027
#
# makefile for the second practical assignment A1 (2026/2027)
#
# adapted for AAD_A2 (8 bits at a time circuits, regression tests, archive)
#
# makefile automatic variables:
#   $@ is the name of the target
#   $< is the name of the first prerequisite
#   $^ is the list of names of all prerequisites (without duplicates)
#
# main targets:
#   make cksum_tests            -- compare the C programs with cksum
#   make tb.vcd                 -- simulate the 1 bit at a time circuit                 (FILE=... to choose the input file)
#   make tb8_rom.vcd            -- simulate the 8 bits at a time circuit with a ROM     (FILE=... to choose the input file)
#   make tb8_no_rom.vcd         -- simulate the 8 bits at a time circuit without a ROM  (FILE=... to choose the input file)
#   make table_tb.vcd           -- exhaustive comparison of the ROM and of the xor gates that replace it
#   make sim                    -- all of the above simulations
#   make test                   -- regression test (many files, all circuits, compared with cksum)
#   make archive                -- create the archive to be delivered (STUDENTS=NNNNNN_MMMMMM)
#   make clean
#

FILE     ?= test_file_one_byte
STUDENTS ?= NNNNNN_MMMMMM

VHDL_1   = crc32_1_bit_at_a_time.vhd
VHDL_8   = crc32_8_bits_at_a_time.vhd crc32_8_bits_at_a_time_no_rom.vhd
SOURCES  = manifest.txt makefile run_tests.sh \
           cksum_1_bit_at_a_time.c cksum_8_bits_at_a_time.c gen_crc32_vhdl.c \
           $(VHDL_1) $(VHDL_8) table_tb.vhd \
           test_file_empty test_file_one_byte

.PHONY:	all sim test archive


#
# default: build the C programs and run all simulations
#

all:			cksum_tests sim


#
# clean up
#

clean:
	rm -f cksum_1_bit_at_a_time cksum_8_bits_at_a_time gen_crc32_vhdl
	rm -f work-*.cf tb*
	rm -f table_tb.vcd
	rm -f a.out
	rm -rf test_run


#
# cksum computation 1 bit at a time and 8 bits at a time (C code)
#

cksum_1_bit_at_a_time:	cksum_1_bit_at_a_time.c makefile
	cc -Wall -Wextra -Wundef -Wshadow -march=native -O2 -DDO_VHDL_TESTBENCH=1 -o $@ $<

cksum_8_bits_at_a_time:	cksum_8_bits_at_a_time.c makefile
	cc -Wall -Wextra -Wundef -Wshadow -march=native -O2 -DDO_VHDL_TESTBENCH=1 -o $@ $<

cksum_tests:		cksum_1_bit_at_a_time cksum_8_bits_at_a_time test_file_empty test_file_one_byte makefile
	@echo "\e[32mcksum output:\e[0m"                  ; cksum                    test_file_empty test_file_one_byte
	@echo "\e[32mcksum_1_bit_at_a_time output:\e[0m"  ; ./cksum_1_bit_at_a_time  test_file_empty test_file_one_byte
	@echo "\e[32mcksum_8_bits_at_a_time output:\e[0m" ; ./cksum_8_bits_at_a_time test_file_empty test_file_one_byte


#
# generator of the ROM contents and of the xor equations (used to write the 8 bits at a time circuits)
#

gen_crc32_vhdl:		gen_crc32_vhdl.c makefile
	cc -Wall -Wextra -Wundef -Wshadow -march=native -O2 -o $@ $<


#
# VHDL simulation
#

sim:			tb.vcd tb8_rom.vcd tb8_no_rom.vcd table_tb.vcd

# 1 bit at a time
.PHONY:	tb.vcd
tb.vcd:			$(VHDL_1) cksum_1_bit_at_a_time $(FILE)
	./cksum_1_bit_at_a_time $(FILE)
	rm -f work-*.cf tb.vcd
	ghdl -i --std=08 $(VHDL_1) tb_0.vhd
	ghdl -m --std=08 crc_tb
	ghdl -r --std=08 crc_tb --vcd=tb.vcd

# 8 bits at a time, with the ROM
.PHONY:	tb8_rom.vcd
tb8_rom.vcd:		$(VHDL_8) cksum_8_bits_at_a_time $(FILE)
	./cksum_8_bits_at_a_time $(FILE) 2> /dev/null
	rm -f work-*.cf tb8_rom.vcd
	ghdl -i --std=08 $(VHDL_8) tb8_0.vhd
	ghdl -m --std=08 crc8_tb
	ghdl -r --std=08 crc8_tb -guse_rom=true --vcd=tb8_rom.vcd

# 8 bits at a time, without the ROM (same testbench)
.PHONY:	tb8_no_rom.vcd
tb8_no_rom.vcd:		$(VHDL_8) cksum_8_bits_at_a_time $(FILE)
	./cksum_8_bits_at_a_time $(FILE) 2> /dev/null
	rm -f work-*.cf tb8_no_rom.vcd
	ghdl -i --std=08 $(VHDL_8) tb8_0.vhd
	ghdl -m --std=08 crc8_tb
	ghdl -r --std=08 crc8_tb -guse_rom=false --vcd=tb8_no_rom.vcd

# ROM versus xor gates, all 256 addresses
.PHONY:	table_tb.vcd
table_tb.vcd:		$(VHDL_8) table_tb.vhd
	rm -f work-*.cf table_tb.vcd
	ghdl -i --std=08 $(VHDL_8) table_tb.vhd
	ghdl -m --std=08 table_tb
	ghdl -r --std=08 table_tb --vcd=table_tb.vcd


#
# regression test
#

test:			run_tests.sh cksum_1_bit_at_a_time cksum_8_bits_at_a_time $(VHDL_1) $(VHDL_8) table_tb.vhd
	bash ./run_tests.sh


#
# archive to be delivered (source code and presentation, no executables)
#

archive:		$(SOURCES) presentation.pdf
	rm -rf $(STUDENTS) $(STUDENTS).tgz
	mkdir $(STUDENTS)
	cp $(SOURCES) presentation.pdf $(STUDENTS)/
	tar czf $(STUDENTS).tgz $(STUDENTS)
	rm -rf $(STUDENTS)
	@echo "created $(STUDENTS).tgz"
