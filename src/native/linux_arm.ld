ENTRY(_start)

PHDRS
{
  text PT_LOAD FLAGS(5); /* PF_R | PF_X */
  data PT_LOAD FLAGS(6); /* PF_R | PF_W */
}

SECTIONS
{
  . = 0x00010000;

  .text : ALIGN(4) {
    *(.text._start)
    *(.text .text.*)
    *(.rodata .rodata.*)
  } :text

  . = ALIGN(0x1000);

  .data : ALIGN(4) {
    *(.data .data.*)
  } :data

  .bss : ALIGN(4) {
    __bss_start = .;
    *(.bss .bss.*)
    *(COMMON)
    __bss_end = .;
  } :data

  /DISCARD/ : {
    *(.ARM.exidx* .ARM.extab* .note* .comment* .eh_frame*)
  }
}
