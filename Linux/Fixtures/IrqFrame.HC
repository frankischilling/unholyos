// A software vector supplies the error-code word normally pushed by the CPU.
asm {
IRQ_CODE_GATE::
  PUSH U8 37
  JMP R11
_IRQ_CODE_TEST::
  PUSH R11
  MOV R11,U64 16[RSP]
  MOV EAX,0x12345678
  INT 0x42
  POP R11
  RET1 8
}
_extern _IRQ_CODE_TEST I64 IrqCodeTest(U8 *handler);

I64 irq_code_seen;

haserrcode interrupt U0 IrqCodeHandler()
{
  I64 noreg error;
  MOV RAX,U64 8[RBP]
  MOV &error[RBP],RAX
  irq_code_seen=error;
}

U0 IrqCodeCheck()
{
  U8 *prev=IntEntryGet(I_USER+2);
  I64 old=IntEntrySet(I_USER+2,IRQ_CODE_GATE);
  I64 saved_rax=IrqCodeTest(&IrqCodeHandler);
  I64 gate=IntEntrySet(I_USER+2,prev);
  "IRQ frame %d %d %d %d\n",irq_code_seen,saved_rax==0x12345678,
      old==prev,gate==IRQ_CODE_GATE && IntEntryGet(I_USER+2)==prev;
}
IrqCodeCheck;
