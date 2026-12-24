SECTIONS
{
  . = 0x15A829000;
  .all : {
    *(.text*) *(.rdata*) *(.rodata*) *(.data*)
    . = ALIGN(16);
    _import_start = .;
    KEEP(SORT(*)(.idata$2)) KEEP(SORT(*)(.idata$3))
    LONG(0); LONG(0); LONG(0); LONG(0); LONG(0);
    _import_end = .;
    SORT(*)(.idata$4) SORT(*)(.idata$5) SORT(*)(.idata$6) SORT(*)(.idata$7)
    . = ALIGN(16);
    *(.bss*) *(COMMON)
    _end_all = .;
  }
}
