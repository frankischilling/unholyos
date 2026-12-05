asm {
ASM_FLOAT_MOV::
  MOV RAX,1.0
  MOV RDX,-1.0
  AND AX,~0x0C00
  MOV ECX,
    1<<1|
    1<<2|1<<3
  RET
ASM_FLOAT_DATA::
  DU64 -0.0, +0.25, (2+1.0)*0.5, 8.0/4-1.5, 5.5%3.0, 1.0|2.0;
}

_extern ASM_FLOAT_MOV U8 asm_float_mov;
_extern ASM_FLOAT_DATA U64 asm_float_data;

U0 AsmFloatCheck()
{
  I64 checks=0;
  U8 *p=&asm_float_mov;
  U64 *data=&asm_float_data;
  if (p[0](U16)==0xB848 && p[2](U64)==0x3FF0000000000000 &&
      p[10](U16)==0xBA48 && p[12](U64)==0xBFF0000000000000) checks|=1;
  // TempleOS scales the decimal mantissa with Pow10I64.
  if (data[0]==0x8000000000000000 && data[1]==0x3FD0000000000001) checks|=2;
  if (data[2]==0x3FF8000000000000 && data[3]==0x3FE0000000000000 &&
      data[4]==0x4004000000000000) checks|=4;
  if (data[5]==0x7FF0000000000000) checks|=8;
  if (p[20](U32)==0xF3FF2566 && p[24]==0xB9 && p[25](U32)==14) checks|=16;
  "Asm float %X DONE\n",checks;
}

AsmFloatCheck;
