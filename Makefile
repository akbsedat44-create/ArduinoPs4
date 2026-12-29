TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
PROJDIR := $(shell pwd)
INTDIR := $(PROJDIR)/build
OUTPUT := eboot.bin

CC := clang++
LD := ld.lld
CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -nostdinc -nostdinc++ -isystem $(TOOLCHAIN)/include -isystem $(TOOLCHAIN)/include/c++/v1
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(TOOLCHAIN)/lib/crt1.o -lc -lkernel -lc++ -lScePosix

all: $(OUTPUT)

$(OUTPUT): main.cpp ; mkdir -p $(INTDIR) && $(CC) $(CFLAGS) -c main.cpp -o $(INTDIR)/main.o && $(LD) $(INTDIR)/main.o -o $(INTDIR)/eboot.elf $(LDFLAGS) && $(TOOLCHAIN)/bin/linux/create-fself -in=$(INTDIR)/eboot.elf --out=$(OUTPUT) --eboot=$(OUTPUT) --paid 0x3800000000000011

clean: ; rm -rf $(INTDIR) $(OUTPUT)
