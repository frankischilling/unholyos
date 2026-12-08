asm {
_ASM_CALL_PROBE_VALUE::
  MOV RAX,ToI64(Sqrt(144.0)*3)+6
  RET
ASM_CALL_PROBE_DATA::
  DU64 Sin(1.0), ToI64(Sqrt(81.0)), ToF64(5);
  DU64 ASM_CALL_PROBE_END-ASM_CALL_PROBE_DATA+ToI64(3.0);
  DU8 ToI64(2.0) DUP(ToI64(15.0));
ASM_CALL_PROBE_END:
}

_extern _ASM_CALL_PROBE_VALUE I64 AsmCallProbeValue();
_extern ASM_CALL_PROBE_DATA U64 asm_call_probe_data;

U0 AsmCallProbe()
{
  U64 *p=&asm_call_probe_data;
  I64 checks=0;
  if (AsmCallProbeValue==42)
    checks|=1;
  if (p[0]==Sin(1.0)(U64) && p[1]==9 && p[2]==0x4014000000000000)
    checks|=2;
  if (p[3]==37)
    checks|=4;
  if (p[4](U16)==0x0F0F)
    checks|=8;
  "Asm calls %X DONE\n",checks;
}

AsmCallProbe;
