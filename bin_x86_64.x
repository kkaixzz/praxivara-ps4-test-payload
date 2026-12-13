/*
 * Linker script for the raw .bin payload.
 *
 * Based on bin_x86_64.x from ps4-payload-dev/elfldr
 * (Copyright (C) 2025 John Tornblom, GPLv3+).
 *
 * Everything (code, read-only data, data, bss) goes into ONE .text output
 * section so `objcopy -O binary --only-section=.text` produces a single flat,
 * position-independent blob. .text.start (holding bin_entry) is placed first,
 * so the bin loader, which jumps to byte 0, lands on the entry point.
 */

OUTPUT_FORMAT("elf64-x86-64")
OUTPUT_ARCH(i386:x86-64)

PHDRS {
  ph_all PT_LOAD;
}

SECTIONS {
  _start = .;
  .text : {
    KEEP(*(.text.start))
    *(.text .text.*)
    *(.rodata .rodata.*)
    *(.data .data.*)
    *(.bss .bss.*)
    *(COMMON)
  } : ph_all
}
