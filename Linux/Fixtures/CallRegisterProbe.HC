// Entry registers and variadic stack frames from Terry A. Davis's Kernel/KUtils.HC.
asm {
_CALL_IMAGE::
  PUSH RBP
  MOV RBP,RSP
  PUSH RDI
  MOV RDI,U64 SF_ARG1[RBP]
  MOV U64 [RDI],RAX
  MOV U64 8[RDI],RDX
  MOV U64 16[RDI],RCX
  MOV U64 24[RDI],RSI
  MOV RAX,U64 SF_ARG2[RBP]
  POP RDI
  POP RBP
  RET1 16

_CALL_IMAGE_IND::
  PUSH RBP
  MOV RBP,RSP
  PUSH 37
  PUSH U64 SF_ARG1[RBP]
  PUSH 2
  PUSH U64 SF_ARG2[RBP]
  MOV RAX,0x12345678
#ifaot
  IMPORT _CALL_IND;
  CALL _CALL_IND
#else
  CALL &CallInd
#endif
  ADD RSP,32
  POP RBP
  RET1 16
}
_extern _CALL_IMAGE I64 CallImage(I64 *a,I64 x);
_extern _CALL_IMAGE_IND I64 CallImageInd(I64 *a,U8 *fp);

U0 CallRegisterProbe()
{
  I64 a[4],checks=0;
  I64 (*saved)(...);
  U8 *name="CallImage",*stk=GetRSP;
  CHashFun *typed=HashFind(name,Fs->hash_table,HTT_FUN);
  if (CallImageInd(a,&CallImage)==37 && a[0]==0x12345678 && a[1]==&CallImage &&
      !a[2] && GetRSP==stk)
    checks|=1;
  if (!CallImageInd(a,NULL) && GetRSP==stk)
    checks|=2;
  saved=ext[EXT_DBG_RESUME];
  ext[EXT_DBG_RESUME]=&CallImage;
  if (CallExtNum(EXT_DBG_RESUME,a,41)==41 && a[0]==&CallImage &&
      a[1]==EXT_DBG_RESUME && !a[2] && GetRSP==stk)
    checks|=4;
  ext[EXT_DBG_RESUME]=NULL;
  if (!CallExtNum(EXT_DBG_RESUME,a,41) && GetRSP==stk)
    checks|=8;
  ext[EXT_DBG_RESUME]=saved;
  // A loaded module has its own _CALL_IMAGE export. The typed name
  // still belongs to the source run in this task.
  if (typed && CallExtStr(name,a,43)==43 && a[0]==typed->exe_addr &&
      a[3]==name && GetRSP==stk)
    checks|=16;
  if (CallExtStr("_CALL_IMAGE",a,47)==47 && a[0]==&CallImage && GetRSP==stk)
    checks|=32;
  if (!CallExtStr("AbsentCallImage",a,53) && GetRSP==stk)
    checks|=64;
  "Call registers %X DONE\n",checks;
}

CallRegisterProbe;
