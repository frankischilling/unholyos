asm {
ASM_DATA_LIST_START::
  DU8
    "AB" 3 DUP(
      0x2A
    ),
    "C",
    ;
  DU16 0x1234
       0xABCD;
  DU8;
  DU32 @@End-ASM_DATA_LIST_START,
       @@Code-ASM_DATA_LIST_START;
  DU64 0x123456789ABCDEF0,
       0x0FEDCBA987654321;
@@End:
@@Code:
  MOV RAX,0x42
  RET
}

_extern ASM_DATA_LIST_START U8 asm_data_list_start;
U0 AsmDataListCheck()
{
  U8 *p=&asm_data_list_start;
  I64 checks=0;
  if (p[0]=='A' && p[1]=='B' && p[5]=='C') checks|=1;
  if (p[2]==0x2A && p[3]==0x2A && p[4]==0x2A) checks|=2;
  if (p[6](U16)==0x1234 && p[8](U16)==0xABCD) checks|=4;
  if (p[10](U32)==34 && p[14](U32)==34) checks|=8;
  if (p[18](U64)==0x123456789ABCDEF0 &&
      p[26](U64)==0x0FEDCBA987654321) checks|=16;
  if (Call(p+34)==0x42) checks|=32;
  "Asm data list %X DONE\n",checks;
}
AsmDataListCheck;
