_extern _CALL_IND I64 ABIInd(I64 (*fp)(...),...);
_extern _CALLEXTSTR I64 ABIStr(U8 *name,...);
_extern _CALLEXTNUM I64 ABINum(I64 num,...);
_extern SYS_EXTERN_TABLE I64 (**abi_ext)(...);
_extern _FAR_CALL32 Bool ABIFar(U0 (*fp)());
_extern SYS_PCI_SERVICES U32 abi_pci;
_extern C32_EAX U32 abi_eax;
_extern C32_EBX U32 abi_ebx;
_extern C32_ECX U32 abi_ecx;
_extern C32_EDX U32 abi_edx;
_extern C32_ESI U32 abi_esi;
_extern C32_EDI U32 abi_edi;
_extern C32_EFLAGS U32 abi_eflags;

class CABIProbeSema
{
  U64 flags;
  U8 pad[120];
};
_extern SYS_SEMAS CABIProbeSema abi_semas[21];

asm {
_ABI_FAR_NULL_FLAGS::
  STC
  PUSH 0
  CALL _FAR_CALL32
  PUSHFD
  POP RAX
  RET
}
_extern _ABI_FAR_NULL_FLAGS I64 ABIFarNullFlags();

I64 ABITriple(I64 a,I64 b,I64 c)
{
  return a+2*b+4*c;
}

I64 ABINoArgs()
{
  return 42;
}

I64 CallABIProbe()
{
  I64 checks=0,flags;
  U64 bits=0;
  I64 (*old)(...);
  old=abi_ext[4];
  if (ABIInd(&ABITriple,2,3,4)==24 && ABIInd(&ABINoArgs)==42)
    checks|=1;
  if (ABIStr("ABITriple",2,3,4)==24 && ABIStr("ABINoArgs")==42)
    checks|=2;
  if (!ABIStr("_BEQU",&bits,9,TRUE) && bits==0x200)
    checks|=4;
  abi_ext[4]=&ABITriple;
  if (ABINum(4,2,3,4)==24)
    checks|=8;
  abi_ext[4]=NULL;
  if (!ABIInd(NULL,4,5) && !ABIStr("NoABIProbeSymbol",4,5) && !ABINum(4,4,5))
    checks|=16;
  abi_ext[4]=old;

  flags=GetRFlags;
  CLI
  while (LBts(&abi_semas[12].flags,0))
    Yield;
  abi_eax=0xB10A;
  abi_ebx=0;
  abi_edi=0;
  if ((ABIFarNullFlags()&0x41)==0x40 && !ABIFar(NULL) && ABIFar(abi_pci) &&
        !(abi_eax&0xFF00) &&
        abi_ecx==0x12378086)
    checks|=32;
  LBtr(&abi_semas[12].flags,0);
  SetRFlags(flags);

  if (&abi_eax+1==&abi_ebx && &abi_ebx+1==&abi_ecx &&
        &abi_ecx+1==&abi_edx && &abi_edx+1==&abi_esi &&
        &abi_esi+1==&abi_edi && &abi_edi+1==&abi_eflags)
    checks|=64;
  "Call ABI %02X DONE\n",checks;
  return checks;
}

CallABIProbe;
