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

asm {
USE16
ASM_MOFFS16::
  MOV AX,U16 [0x1234]
  MOV U16 [0xBEEF],AX
  MOV EAX,U32 [0x4567]
USE32
ASM_MOFFS32::
  MOV EAX,U32 [0x12345678]
  MOV U32 [0x89ABCDEF],EAX
  MOV AX,FS:U16 [0x10203040]
  MOV EAX,U32 [ECX+0x44]
ASM_MOFFS_END::
}

asm {
USE16
ASM_X87_MEM16::
  FLD U64 [EAX]
  FMUL ST0,U64 [ECX]
  FSTP U64 8[EBX]
USE32
ASM_X87_MEM32::
  FLD U64 [EAX]
  FMUL ST0,U64 [ECX]
  FSTP U64 8[EBX]
ASM_X87_MEM_END::
}

_extern ASM_X87_MEM16 U8 asm_x87_mem16;
_extern ASM_X87_MEM32 U8 asm_x87_mem32;
_extern ASM_X87_MEM_END U8 asm_x87_mem_end;
_extern ASM_MOFFS16 U8 asm_moffs16;
_extern ASM_MOFFS32 U8 asm_moffs32;
_extern ASM_MOFFS_END U8 asm_moffs_end;
_extern ASM_DIRECTIVE_START U8 asm_directive_start;
U0 AsmDirectiveCheck()
{
  U8 *p=&asm_directive_start;
  I64 checks=0;
  if (p[0]==0x12 && p[1](U16)==0x3456) checks|=1;
  if (p[3]==0x78 && p[4]==0x90 && p[5]==0xAB) checks|=2;
  if (p[6]==0xCD) checks|=4;
  p=&asm_moffs16;
  if (p[0]==0xA1 && p[1](U16)==0x1234 && p[3]==0xA3 &&
      p[4](U16)==0xBEEF && p[6](U16)==0xA166 && p[8](U16)==0x4567)
    checks|=8;
  p=&asm_moffs32;
  if (p[0]==0xA1 && p[1](U32)==0x12345678 &&
      p[5]==0xA3 && p[6](U32)==0x89ABCDEF)
    checks|=0x10;
  if (p[10](U16)==0x6664 && p[12]==0xA1 && p[13](U32)==0x10203040 &&
      p[17](U16)==0x418B && p[19]==0x44 &&
      &asm_moffs_end-&asm_moffs16==30)
    checks|=0x20;
  p=&asm_x87_mem16;
  if (&asm_x87_mem32-p==10 && p[0](U32)==0x6700DD67 &&
      p[4](U16)==0x09DC && p[6](U32)==0x085BDD67)
    checks|=0x40;
  p=&asm_x87_mem32;
  if (&asm_x87_mem_end-p==7 && p[0](U32)==0x09DC00DD &&
      p[4](U16)==0x5BDD && p[6]==8)
    checks|=0x80;
  "Asm directives %X DONE\n",checks;
}
AsmDirectiveCheck;
