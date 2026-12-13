# Build the PS4 payload with the ps4-payload-sdk.
#
# Usage:
#   export PS4_PAYLOAD_SDK=/opt/ps4-payload-sdk
#   make              # builds praxivara-test.elf
#   make test PS4_HOST=<ps4-ip>   # build and send to an ELF loader on port 9021

PS4_HOST ?= ps4
PS4_PORT ?= 9021

ifdef PS4_PAYLOAD_SDK
  include $(PS4_PAYLOAD_SDK)/toolchain/orbis.mk
else
  $(error PS4_PAYLOAD_SDK is undefined)
endif

PAYLOAD := praxivara-test.elf
SRCS    := main.c
CFLAGS  := -Wall -Werror -g

all: $(PAYLOAD)

$(PAYLOAD): $(SRCS)
	$(CC) $(CFLAGS) $^ -o $@

clean:
	-rm -f *.o *.elf

test: $(PAYLOAD)
	$(PS4_DEPLOY) -h $(PS4_HOST) -p $(PS4_PORT) $^

.PHONY: all clean test
