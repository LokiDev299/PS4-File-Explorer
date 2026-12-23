TITLE       := PS4 File Explorer
VERSION     := 01.00
TITLE_ID    := PFE000001
CONTENT_ID  := IV0000-PFE000001_00-PS4FILEEXPLORER00
LIBS        := -lc -lkernel -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSDL2
TOOLCHAIN   := $(OO_PS4_TOOLCHAIN)
BINDIR      := $(TOOLCHAIN)/bin/linux
PROJDIR     := src
INTDIR      := build
CFLAGS      := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c -O2 -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -I$(TOOLCHAIN)/include/SDL2
LDFLAGS     := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o
.PHONY: all clean
all: $(CONTENT_ID).pkg

$(INTDIR)/main.o: $(PROJDIR)/main.c $(PROJDIR)/font.h
	mkdir -p $(INTDIR)
	clang-18 $(CFLAGS) -o $@ $<

eboot.bin: $(INTDIR)/main.o
	ld.lld-18 $< -o $(INTDIR)/main.elf $(LDFLAGS)
	$(BINDIR)/create-fself -in=$(INTDIR)/main.elf -out=$(INTDIR)/main.oelf --eboot "eboot.bin" --paid 0x3800000000000011

sce_sys/icon0.png: scripts/icon.py
	python3 scripts/icon.py

sce_sys/about/right.sprx:
	mkdir -p sce_sys/about
	cp $(TOOLCHAIN)/samples/SDL2/sce_sys/about/right.sprx $@

sce_sys/param.sfo: Makefile
	mkdir -p sce_sys
	$(BINDIR)/PkgTool.Core sfo_new $@
	$(BINDIR)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(BINDIR)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(BINDIR)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(BINDIR)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(BINDIR)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(BINDIR)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(BINDIR)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(BINDIR)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(BINDIR)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(BINDIR)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

pkg.gp4: eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png
	$(BINDIR)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"

$(CONTENT_ID).pkg: pkg.gp4
	$(BINDIR)/PkgTool.Core pkg_build $< .

clean:
	rm -rf $(INTDIR) eboot.bin pkg.gp4 sce_sys $(CONTENT_ID).pkg
