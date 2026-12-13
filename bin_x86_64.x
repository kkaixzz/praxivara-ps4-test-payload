/* Link one flat read-only code/data image with a callable entry at byte 0. */
OUTPUT_FORMAT("elf64-x86-64")
OUTPUT_ARCH(i386:x86-64)
ENTRY(bin_entry)
SECTIONS {
  .payload 0 : {
    KEEP(*(.text.entry))
    *(.text .text.*)
    *(.rodata .rodata.*)
  }
  .unexpected : { *(.data .data.* .bss .bss.* .got .got.* .plt .plt.* COMMON) }
  /DISCARD/ : { *(.comment .note.GNU-stack) }
}
ASSERT(bin_entry == ADDR(.payload), "raw entry is not at offset zero")
ASSERT(SIZEOF(.unexpected) == 0, "raw payload must not require writable static storage or linkage tables")
