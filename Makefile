TITLE := PS4 File Explorer
VERSION := 01.00
TITLE_ID := BREW00777
CONTENT_ID := IV0000-BREW00777_00-FILEEXPLORER0000
SDK := $(OO_PS4_TOOLCHAIN)
TOOLS := $(SDK)/bin/linux
CC := clang-18
LD := ld.lld-18
CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -isysroot $(SDK) -isystem $(SDK)/include -O2
LIBS := -lSDL2 -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType -lc -lkernel
LDFLAGS := -m elf_x86_64 -pie --script $(SDK)/link.x --eh-frame-hdr -L$(SDK)/lib
.PHONY: all clean
all: $(CONTENT_ID).pkg
build/main.o: src/main.c src/font.h
	mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@
eboot.bin: build/main.o
	$(LD) $< -o build/main.elf $(LDFLAGS) $(LIBS) $(SDK)/lib/crt1.o
	$(TOOLS)/create-fself -in=build/main.elf -out=build/main.oelf --eboot eboot.bin --paid 0x3800000000000011
sce_sys/icon0.png: scripts/icon.py
	python3 scripts/icon.py
sce_sys/about/right.sprx:
	mkdir -p sce_sys/about
	cp $(SDK)/samples/SDL2/sce_sys/about/right.sprx $@
sce_sys/param.sfo: Makefile
	mkdir -p sce_sys
	$(TOOLS)/PkgTool.Core sfo_new $@
	$(TOOLS)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(TOOLS)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value $(VERSION)
	$(TOOLS)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(TOOLS)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value gd
	$(TOOLS)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value $(CONTENT_ID)
	$(TOOLS)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(TOOLS)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(TOOLS)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(TOOLS)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value $(TITLE_ID)
	$(TOOLS)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value $(VERSION)
pkg.gp4: eboot.bin sce_sys/icon0.png sce_sys/about/right.sprx sce_sys/param.sfo
	$(TOOLS)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"
$(CONTENT_ID).pkg: pkg.gp4
	$(TOOLS)/PkgTool.Core pkg_build $< .
clean:
	rm -rf build eboot.bin pkg.gp4 sce_sys *.pkg
