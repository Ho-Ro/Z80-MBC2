BINARIES = dmpzrpg.com exists.com zde17.com zdr.com zdr3.com \
	devmode.com diskedit.com format.com termsize.com verbose.com

.PHONY: all
all: $(BINARIES)

dmpzrpg.com: dmpzrpg.mac
	tnylpo zsm4 =dmpzrpg
	tnylpo link dmpzrpg

exists.com: exists.mac
	tnylpo zsm4 =exists
	tnylpo link exists

zde17.com: zde17.mac
	tnylpo zsm4 =zde17
	tnylpo link zde17

zdr.com: zdr.asm
	tnylpo mac zdr
	tnylpo load zdr

zdr3.com: zdr3.asm
	tnylpo mac zdr3
	tnylpo load zdr3

devmode.com: devmode.pas ubios.pas
	./compile_tp3.py $<

diskedit.com: diskedit.pas hexio.pas ubios.pas
	./compile_tp3.py $<

format.com: format.pas ubios.pas
	./compile_tp3.py $<

termsize.com: termsize.pas
	./compile_tp3.py $<

verbose.com: verbose.pas
	./compile_tp3.py $<

.PHONY: clean
clean:
	rm -f *.rel

.PHONY: distclean
distclean: clean
	rm -f $(BINARIES)
