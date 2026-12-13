# Build the PS4 payload with the ps4-payload-sdk (https://github.com/ps4-payload-dev/sdk).
#
# Outputs:
#   praxivara-test.elf  ELF payload  -> ELF loader (elfldr port 9021, or GoldHEN BinLoader)
#   praxivara-test.bin  raw payload  -> Payload Guest / GoldHEN BinLoader (port 9090)
#
# Usage:
#   export PS4_PAYLOAD_SDK=/opt/ps4-payload-sdk
#   make                                 # builds both files
#   make test     PS4_HOST=<ps4-ip>      # send the .elf to an ELF loader on port 9021
#   make test-bin PS4_HOST=<ps4-ip>      # send the .bin to GoldHEN's BinLoader on port 9090

PS4_HOST     ?= ps4
PS4_PORT     ?= 9021
PS4_BIN_PORT ?= 9090

ifdef PS4_PAYLOAD_SDK
  include $(PS4_PAYLOAD_SDK)/toolchain/orbis.mk
else
  $(error PS4_PAYLOAD_SDK is undefined)
endif

ELF    := praxivara-test.elf
BIN    := praxivara-test.bin
SRCS   := main.c
CFLAGS := -Wall -Werror -g

all: $(ELF) $(BIN)

# 1) The normal SDK ELF payload.
$(ELF): $(SRCS)
	$(CC) $(CFLAGS) $^ -o $@

# 2) Embed the finished ELF as a C byte array for the .bin bootstrap
#    (uses od from coreutils, so no extra tools are needed).
payload_elf.c: $(ELF)
	echo '/* generated from $< by the Makefile - do not edit */' > $@
	echo 'static unsigned char payload_elf[] = {' >> $@
	od -An -v -tx1 $< | sed 's/ \([0-9a-f][0-9a-f]\)/0x\1,/g' >> $@
	echo '};' >> $@

# 3) Compile the bootstrap (tiny in-memory ELF loader + embedded ELF).
bootstrap-bin.o: bootstrap-bin.c payload_elf.c
	$(CC) $(CFLAGS) -fPIC -c bootstrap-bin.c -o $@

# 4) Link with bin_x86_64.x so bin_entry() is at offset 0, then keep only the
#    raw bytes of .text (code + data) -> a flat binary payload.
$(BIN): bootstrap-bin.o bin_x86_64.x
	$(LD) -T bin_x86_64.x -o bootstrap-bin.elf bootstrap-bin.o
	$(OBJCOPY) -O binary --only-section=.text bootstrap-bin.elf $@

clean:
	-rm -f *.o *.elf *.bin payload_elf.c

test: $(ELF)
	$(PS4_DEPLOY) -h $(PS4_HOST) -p $(PS4_PORT) $^

test-bin: $(BIN)
	$(PS4_DEPLOY) -h $(PS4_HOST) -p $(PS4_BIN_PORT) $^

.PHONY: all clean test test-bin
