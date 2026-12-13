.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

PS4_HOST ?= ps4
PS4_PORT ?= 9021
PS4_BIN_PORT ?= 9090
READELF ?= readelf

ifdef PS4_PAYLOAD_SDK
include $(PS4_PAYLOAD_SDK)/toolchain/orbis.mk
else
$(error Set PS4_PAYLOAD_SDK to the installed PS4 payload SDK directory)
endif

ELF := praxivara-test.elf
BIN := payload.bin
CFLAGS := -Wall -Wextra -Werror
RAWFLAGS := -Os -fPIC -ffreestanding -fno-builtin -fno-stack-protector \
            -fno-unwind-tables -fno-asynchronous-unwind-tables -mno-red-zone

all: $(ELF) $(BIN) ci-publish

$(ELF): main.c Makefile
	$(CC) $(CFLAGS) -g $< -o $@

# Compile without the SDK's runtime; use the SDK only as a cross-toolchain.
payload-bin.o: main.c Makefile
	$(CC) $(CFLAGS) $(RAWFLAGS) -DRAW_BIN -c $< -o $@
	$(READELF) -Wr $@ > $@.relocs
	awk '/R_X86_64_/ && $$3 != "R_X86_64_PC32" && $$3 != "R_X86_64_PLT32" { print; bad=1 } END { exit bad+0 }' $@.relocs

payload-bin-link.elf: payload-bin.o bin_x86_64.x Makefile
	$(LD) --static --no-undefined -T bin_x86_64.x -o $@ $<
	$(READELF) -h $@ | grep -E 'Entry point address:[[:space:]]*0x0[[:space:]]*$$'
	$(READELF) -Wr $@ | grep -F 'There are no relocations in this file.'

$(BIN): payload-bin-link.elf
	$(OBJCOPY) -O binary --only-section=.payload $< $@
	test -s $@
	test "$$(head -c4 $@ | od -An -tx1 | tr -d ' \n')" != 7f454c46
	@echo "$@: $$(wc -c < $@) bytes; entry at byte 0, no load-time relocations"

# Keep the installed workflow unchanged; it publishes the ELF in its own step.
ci-publish: $(ELF) $(BIN)
ifeq ($(GITHUB_ACTIONS)$(GITHUB_REF)$(NO_MAKE_PUBLISH),truerefs/heads/main)
	bash ci-publish-bin.sh $(BIN)
else
	@echo "ci-publish: skipped"
endif

clean:
	rm -f $(ELF) $(BIN) payload-bin.o payload-bin.o.relocs payload-bin-link.elf

test: $(ELF)
	$(PS4_DEPLOY) -h $(PS4_HOST) -p $(PS4_PORT) $<

test-bin: $(BIN)
	socat - TCP:$(PS4_HOST):$(PS4_BIN_PORT) < $<

.PHONY: all ci-publish clean test test-bin
