.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

PS4_HOST ?= ps4
PS4_PORT ?= 9021
PS4_BIN_PORT ?= 9090
READELF ?= readelf
HOSTCC ?= cc
export LC_ALL := C

ifdef PS4_PAYLOAD_SDK
include $(PS4_PAYLOAD_SDK)/toolchain/orbis.mk
else
$(error Set PS4_PAYLOAD_SDK to the installed PS4 payload SDK directory)
endif

ELF := praxivara-test.elf
BIN := payload.bin
LAUNCHER_BIN := praxivara-launcher.bin
CFLAGS := -Wall -Wextra -Werror
RAWFLAGS := -Os -fPIC -ffreestanding -fno-builtin -fno-stack-protector \
            -fno-unwind-tables -fno-asynchronous-unwind-tables -mno-red-zone
LAUNCHER_FLAGS := $(RAWFLAGS) -mstackrealign -fno-jump-tables

all: $(ELF) $(BIN) launcher ci-publish

$(ELF): main.c Makefile
	$(CC) $(CFLAGS) -g $< -o $@

payload-bin.o: main.c Makefile
	$(CC) $(CFLAGS) $(RAWFLAGS) -DRAW_BIN -c $< -o $@
	$(check_input_relocations)

launcher-code.o: launcher/launcher.c launcher/menu.h Makefile
	$(CC) $(CFLAGS) $(LAUNCHER_FLAGS) -c $< -o $@
	$(check_input_relocations)

define check_input_relocations
$(READELF) -Wr $@ > $@.relocs
awk '/R_X86_64_/ && $$3 != "R_X86_64_PC32" && $$3 != "R_X86_64_PLT32" { print; bad=1 } END { exit bad+0 }' $@.relocs
endef

payload-bin-link.elf: payload-bin.o bin_x86_64.x Makefile
launcher-bin-link.elf: launcher-code.o bin_x86_64.x Makefile
payload-bin-link.elf launcher-bin-link.elf:
	$(LD) --static --no-undefined -T bin_x86_64.x -o $@ $<
	$(READELF) -h $@ | grep -E 'Entry point address:[[:space:]]*0x0[[:space:]]*$$'
	$(READELF) -Wr $@ | grep -F 'There are no relocations in this file.'

$(BIN): payload-bin-link.elf
$(LAUNCHER_BIN): launcher-bin-link.elf
$(BIN) $(LAUNCHER_BIN):
	$(OBJCOPY) -O binary --only-section=.payload $< $@
	test -s $@
	test "$$(head -c4 $@ | od -An -tx1 | tr -d ' \n')" != 7f454c46
	@echo "$@: $$(wc -c < $@) bytes; entry at byte 0, no load-time relocations"

launcher: $(LAUNCHER_BIN) test-menu

test-menu:
	@set -eu; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	$(HOSTCC) -std=c11 -Wall -Wextra -Werror launcher/menu-test.c -o "$$tmp/menu-test"; "$$tmp/menu-test"

# The existing workflow still handles the original ELF. Do not replace the
# known-good v1.0 payload.bin; publish the separate launcher after tests.
ci-publish: $(ELF) $(BIN) launcher
ifeq ($(GITHUB_ACTIONS)$(GITHUB_REF)$(NO_MAKE_PUBLISH),truerefs/heads/main)
	bash launcher/ci-publish.sh $(LAUNCHER_BIN)
else
	@echo "launcher release publish: skipped"
endif

clean:
	rm -f $(ELF) $(BIN) $(LAUNCHER_BIN) payload-bin.o payload-bin.o.relocs \
	  payload-bin-link.elf launcher-code.o launcher-code.o.relocs launcher-bin-link.elf

test: $(ELF)
	$(PS4_DEPLOY) -h $(PS4_HOST) -p $(PS4_PORT) $<

test-bin: $(BIN)
	socat - TCP:$(PS4_HOST):$(PS4_BIN_PORT) < $<

.PHONY: all launcher test-menu ci-publish clean test test-bin
