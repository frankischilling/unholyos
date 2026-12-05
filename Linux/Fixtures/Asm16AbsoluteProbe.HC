asm {
USE16
ASM16_ABSOLUTE::
  CALL U16 @@Rip
@@Rip:
  POP BX
  SUB BX,@@Rip
  SHR BX,4
  DU16 @@Rip,@@End-ASM16_ABSOLUTE;
@@End:
  DU8 0xAA;
#exe {
  if (TRUE)
    StreamPrint("DU8 0x%X;",0x55);
}
}
