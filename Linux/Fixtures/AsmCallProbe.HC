asm {
_ASM_CALL_PROBE_VALUE::
  MOV RAX,ToI64(Sqrt(144.0)*3)+6
  RET
ASM_CALL_PROBE_DATA::
  DU64 Sin(1.0), ToI64(Sqrt(81.0)), ToF64(5);
  DU64 ASM_CALL_PROBE_END-ASM_CALL_PROBE_DATA+ToI64(3.0);
  DU8 ToI64(2.0) DUP(ToI64(15.0));
ASM_CALL_PROBE_END:

_ASM_CALL_FRAME::
  PUSH RBP
  MOV RBP,RSP
  PUSH RSI
  PUSH RDI
  PUSH R10
  PUSH R11
  PUSH R12
  PUSH R13
  MOV R13,RBP
  SUB RSP,U64 40[RBP]
  MOV R12,RSP
  MOV RSI,U64 32[RBP]
  MOV RCX,U64 24[RBP]
@@push:
  PUSH U64 -8[RSI+RCX*8]
  DEC RCX
  JNZ @@push
  MOV RSI,17
  MOV RDI,23
  MOV R10,31
  MOV R11,43
  MOV RAX,U64 16[RBP]
  CALL RAX
  CMP RSP,R12
  JNE @@fail
  CMP RBP,R13
  JNE @@fail
  CMP RSI,17
  JNE @@fail
  CMP RDI,23
  JNE @@fail
  CMP R10,31
  JNE @@fail
  CMP R11,43
  JNE @@fail
  MOV RAX,1
  JMP @@done
@@fail:
  XOR RAX,RAX
@@done:
  LEA RSP,-48[R13]
  POP R13
  POP R12
  POP R11
  POP R10
  POP RDI
  POP RSI
  POP RBP
  RET1 32
}

_extern _ASM_CALL_PROBE_VALUE I64 AsmCallProbeValue();
_extern ASM_CALL_PROBE_DATA U64 asm_call_probe_data;
_extern _ASM_CALL_FRAME I64 AsmCallFrame(I64 fp,I64 cnt,I64 *args,I64 pad);

I64 AsmCallFrames(I64 pad)
{
  I64 a[8],res=0,x=0,y=0,x2=100,y2=100;
  a[0]="AsmFrame";
  a[1]=HTT_FRAME_PTR;
  a[2]=42;
  a[3]=a[4]=0;
  a[5]=Fs;
  if (AsmCallFrame(&HashGenericAdd,6,a,pad) && FramePtr("AsmFrame")==42)
    res|=1;
  a[1]=Fs;
  if (AsmCallFrame(&FramePtrDel,2,a,pad) && !FramePtr("AsmFrame"))
    res|=2;
  a[0]=&x;
  a[1]=&y;
  a[2]=&x2;
  a[3]=&y2;
  a[4]=a[5]=0;
  a[6]=17;
  a[7]=43;
  if (AsmCallFrame(&ClipLine,8,a,pad) && x2==17 && y2==17)
    res|=4;
  x2=y2=100;
  a[6]=47;
  a[7]=23;
  if (AsmCallFrame(&ClipLine,8,a,pad) && x2==23 && y2==23)
    res|=8;
  return res;
}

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
  "Asm calls %X frames %X %X DONE\n",checks,AsmCallFrames(0),AsmCallFrames(8);
}

AsmCallProbe;
