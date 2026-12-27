// OptPass6.HC keeps a temporary in R9 across direct calls when the
// callee's mask allows it. Read R9 before the caller can restore it.
asm {
_NATIVE_R9_CALL::
  PUSH RBP
  MOV RBP,RSP
  PUSH RSI
  PUSH RDI
  PUSH R10
  PUSH R11
  MOV RCX,U64 24[RBP]
  TEST RCX,RCX
  JZ @@call
@@push:
  PUSH U64 24[RBP+RCX*8]
  DEC RCX
  JNZ @@push
@@call:
  MOV R9,0x1122334455667788
  MOV RAX,U64 16[RBP]
  CALL RAX
  MOV RAX,R9
  LEA RCX,-32[RBP]
  CMP RCX,RSP
  JE @@done
  MOV RAX,0
  MOV RSP,RCX
@@done:
  POP R11
  POP R10
  POP RDI
  POP RSI
  POP RBP
  RET1 48
}
_extern _NATIVE_R9_CALL I64 NativeR9Call(I64 fp,I64 argc,I64 a,I64 b,I64 c,I64 d);

Bool NativeR9Check(U8 *name,I64 argc,I64 a=0,I64 b=0,I64 c=0,I64 d=0)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  if (!f || !f->exe_addr || f->arg_cnt!=argc || argc>4 ||
      f->clobbered_reg_mask!=REGG_CLOBBERED ||
      f->used_reg_mask&REGG_STK_TMP)
    return FALSE;
  return NativeR9Call(f->exe_addr,argc,a,b,c,d)==0x1122334455667788;
}

I64 NativeR9Live(I64 noreg n,CDC noreg *dc)
{
  return (n^5)+DCColorChg(dc,4,6);
}

U0 NativeR9Probe()
{
  I64 mask=0;
  CHashFun *call=HashFind("NativeR9Call",Fs->hash_table,HTT_FUN);
  CHashFun *decl=HashFind("ExePutS",Fs->hash_table,HTT_FUN);
  CHashFun *live=HashFind("NativeR9Live",Fs->hash_table,HTT_FUN);
  CDoc *doc=DocNew;
  CDC *dc=DCNew(16,16);
  U8 buf[64];
  U32 src=0x08040201;
  Complex a,b,c;
  if (NativeR9Check("DocPut",1,Fs) && NativeR9Check("DocDisplay",1,Fs) &&
      NativeR9Check("DocBorder",1,Fs) && NativeR9Check("DocBinFindNum",2,doc,33))
    mask|=1;
  if (NativeR9Check("ACSkipCrap",2,"abcd.!!",7) &&
      NativeR9Check("ACPriorWordInStr",4,"abc def",buf,7,64) && !StrCmp(buf,"def"))
    mask|=2;
  MemSet(dc->body,0,dc->width_internal*dc->height);
  if (NativeR9Check("GrPeek0",3,dc,3,4) && NativeR9Check("DCExtentsInit",1,dc) &&
      NativeR9Check("DCColorChg",3,dc,0,4) && dc->body[255]==4 &&
      NativeR9Live(13,dc)==264 && dc->body[0]==6 &&
      NativeR9Check("DCMono",4,dc,6,1,0) && dc->body[255]==1)
    mask|=4;
  if (NativeR9Check("GrBitMap1ToBitMap8",4,buf,&src,4,0) &&
      buf[0]==COLOR_MONO && buf[1]==TRANSPARENT && buf[27]==COLOR_MONO &&
      NativeR9Check("GrBitMap4ToBitMap8",4,buf,&src,4,0) &&
      buf[0]==1 && buf[1]==2 && buf[2]==4 && buf[3]==8 && buf[4]==TRANSPARENT)
    mask|=8;
  if (NativeR9Check("CtrlFindUnique",2,Fs,0) && NativeR9Check("MenuTask",0) &&
      NativeR9Check("IsInHeapCtrl",3,doc,Fs->data_heap,1))
    mask|=16;
  if (NativeR9Check("CEqu",3,&a,0x3FF0000000000000,0x4000000000000000) &&
      NativeR9Check("CAdd",3,&c,&a,&a) && NativeR9Check("CCopy",2,&b,&a) &&
      NativeR9Check("CSub",3,&c,&a,&b) && NativeR9Check("CScale",2,&c,0) &&
      NativeR9Check("ASin",1,0) && NativeR9Check("ACos",1,0))
    mask|=32;
  if (NativeR9Check("Note2Ona",2,3,3) && NativeR9Check("Ona2Note",1,40) &&
      NativeR9Check("Ona2Octave",1,40) && NativeR9Check("tM",0))
    mask|=64;
  if (call && decl && live && call->used_reg_mask==0x36F &&
      call->clobbered_reg_mask==0x33F && decl->used_reg_mask==0x36F &&
      decl->clobbered_reg_mask==0x33F && live->used_reg_mask==0x33F &&
      live->clobbered_reg_mask==0x33F)
    mask|=128;
  DocDel(doc);
  DCDel(dc);
  "Native R9 %X DONE\n",mask;
}

NativeR9Probe;
