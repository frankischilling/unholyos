asm {
ASM_DIRECTIVE_PREFIX::
  DU8 0x5A;
}

asm {
USE16
ASM_DIRECTIVE_START::
  DU8 0x12;
#exe {StreamPrint("ASM_DIRECTIVE_STREAM:: DU16 0x%X;",0x3456);}
#assert ASM_DIRECTIVE_STREAM-ASM_DIRECTIVE_START==1
#assert $$-ASM_DIRECTIVE_STREAM==2
#if $$-ASM_DIRECTIVE_START==3
  DU8 0x78;
#else
  DU8 0;
#endif
@@Local:
  DU8 0x90;
#if $$-@@Local==1
  DU8 0xAB;
#else
  DU8 0;
#endif
#ifaot
#if $$-ASM_DIRECTIVE_PREFIX==7
  DU8 0xCD;
#else
  DU8 0;
#endif
#else
  DU8 0xCD;
#endif
}

_extern ASM_DIRECTIVE_START U8 asm_directive_start;
U0 AsmDirectiveCheck()
{
  U8 *p=&asm_directive_start;
  I64 checks=0;
  if (p[0]==0x12 && p[1](U16)==0x3456) checks|=1;
  if (p[3]==0x78 && p[4]==0x90 && p[5]==0xAB) checks|=2;
  if (p[6]==0xCD) checks|=4;
  "Asm directives %X DONE\n",checks;
}
AsmDirectiveCheck;
