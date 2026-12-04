# CP/M MAKEFILE for the Z80-MBC2-NG CP/M 3 BIOS
#
# Select the variant on the MAKE command line:
#
#   make cpmx512 - 512K system, M: = 288 KB RAM disk
#   make cpmx128 - 128K system, M: = normal SD virtual disk
#   make         - Build both system files
#
# Command line macro assignments are not reliable with all MAKE.COM
# versions, therefore both variants have explicit targets and rules.


#######################
# Uncomment for Linux #
#######################
#
ZXCPM = zxcpm
#
#######################


ZSM4 = $(ZXCPM) zsm4
LINK = $(ZXCPM) link
GENCPM3 = $(ZXCPM) gencpm3
CPM3INFO = $(ZXCPM) cpm3info
PIP = $(ZXCPM) pip
ERA = $(ZXCPM) era
REN = $(ZXCPM) rename


all: cpmx128 cpmx512 cpmxldr.com

cpmx128: cpm3info.com cpmx128.sys cpmx128.com

cpmx512: cpm3info.com cpmx512.sys cpmx512.com


# 128K variant: drive M: is a normal virtual disk
cpmx128.sys: bnkbi128.spr bnkbdos3.spr resbdos3.spr gen128.dat
	$(PIP) bnkbios3.spr=bnkbi128.spr
	$(PIP) gencpm.dat=gen128.dat[w]
	$(GENCPM3) auto
	-@$(CPM3INFO)
	$(ERA) cpmx128.sys
	$(REN) cpmx128.sys=cpm3.sys

# 512K variant: RAM disk on drive M:
cpmx512.sys: bnkbi512.spr bnkbdos3.spr resbdos3.spr gen512.dat
	$(PIP) bnkbios3.spr=bnkbi512.spr
	$(PIP) gencpm.dat=gen512.dat[w]
	$(GENCPM3) auto
	-@$(CPM3INFO)
	$(ERA) cpmx512.sys
	$(REN) cpmx512.sys=cpm3.sys

# Boot into 128K variant
cpmx128.com: bootsys.com cpmx128.sys
	$(PIP) cpmx128.com=bootsys.com[o],cpmx128.sys[o]

# Boot into 512K variant
cpmx512.com: bootsys.com cpmx512.sys
	$(PIP) cpmx512.com=bootsys.com[o],cpmx512.sys[o]


bootsys.com: bootsys.mac
	$(ZSM4) =bootsys
	$(LINK) bootsys
	$(ERA) bootsys.rel
	$(ERA) bootsys.sym


# CPM3INFO tool displays the file content at 0080H..00FFH of CPM3.sys
# This text describes address and size of common and banked BIOS/BDOS
cpm3info.com: cpm3info.mac
	$(ZSM4) =cpm3info
	$(LINK) cpm3info
	$(ERA) cpm3info.rel
	$(ERA) cpm3info.sym


######################
# Banked BIOS images #
######################
#
bnkbi128.spr: bioskrnl.rel boot.rel chario.rel move.rel scb.rel vdisk128.rel
	$(LINK) bnkbi128[B]=bioskrnl,boot,chario,move,scb,vdisk128

bnkbi512.spr: bioskrnl.rel boot.rel chario.rel move.rel scb.rel vdisk512.rel ramdisk.rel
	$(LINK) bnkbi512[B]=bioskrnl,boot,chario,move,scb,vdisk512,ramdisk


################
# BIOS modules #
################
#
bioskrnl.rel: bioskrnl.mac
	$(ZSM4) =bioskrnl

boot.rel: boot.mac iosopcod.lib
	$(ZSM4) =boot/dZPM3=1

chario.rel: chario.mac iosopcod.lib
	$(ZSM4) =chario

move.rel: move.mac iosopcod.lib
	$(ZSM4) =move

scb.rel: scb.mac
	$(ZSM4) =scb

# - VDISKMD=0 uses DPH12 for M:
vdisk128.rel: vdisk.mac iosopcod.lib
	$(ZSM4) vdisk128,=vdisk/dVDISKMD=0

# - VDISKMD=1 adds RAMDISK DPH in vdisk
vdisk512.rel: vdisk.mac iosopcod.lib
	$(ZSM4) vdisk512,=vdisk/dVDISKMD=1

ramdisk.rel: ramdisk.mac
	$(ZSM4) =ramdisk


#######################
# The cpmx.sys loader #
#######################
#
cpmxldr.com: cpmxldr.rel ldrbios.rel
	$(LINK) cpmxldr=cpmxldr,ldrbios

cpmxldr.rel: cpmxldr.mac
	$(ZSM4) =cpmxldr	

ldrbios.rel: ldrbios.mac iosopcod.lib
	$(ZSM4) =ldrbios


# do not use ERA *.rel b/c CP/M ERA will ask when deleting with wildcard
clean:
	$(ERA) cpmxldr.rel
	$(ERA) ldrbios.rel
	$(ERA) bioskrnl.rel
	$(ERA) boot.rel
	$(ERA) chario.rel
	$(ERA) move.rel
	$(ERA) scb.rel
	$(ERA) ramdisk.rel
	$(ERA) vdisk128.rel
	$(ERA) vdisk512.rel
	$(ERA) cpmxldr.sym
	$(ERA) bnkbios3.spr
	$(ERA) bnkbi128.spr
	$(ERA) bnkbi512.spr
	$(ERA) bnkbi128.sym
	$(ERA) bnkbi512.sym

distclean: clean
	$(ERA) cpmx128.sys
	$(ERA) cpmx512.sys
	$(ERA) cpmx128.com
	$(ERA) cpmx512.com
	$(ERA) bootsys.com
	$(ERA) cpm3info.com
	$(ERA) cpmxldr.com
