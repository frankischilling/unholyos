// Terry A. Davis's breakpoint list and debugger declarations in Kernel/KDbg.HC.
Bool DebugRecord(U8 *name,U8 *source,U8 *index,I64 flags,Bool published)
{
  CHashFun *fn=HashFind(name,Fs->hash_table,HTT_FUN);
  return fn && fn->src_link && StrMatch(source,fn->src_link) &&
        fn->idx && !StrCmp(fn->idx,index) && fn->flags==flags &&
        !!(fn->type&HTF_PUBLIC)==published;
}

U0 DebugRecordsProbe()
{
  U8 buf[3];
  CBpt *a=NULL,*b=NULL;
  I64 checks=0;
  Bool old=IsSysDbg;

  if (DebugRecord("TaskRegAddr","KDbg.HC.Z,266","Debugging/Dump",0x8000,FALSE) &&
      DebugRecord("RawDr","KDbg.HC.Z,291","Debugging/Raw Output",0x8000,FALSE) &&
      DebugRecord("BptFind","KDbg.HC.Z,344","Debugging/Debugger",0x8000,FALSE))
    checks|=1;
  if (DebugRecord("RawPrint","KDbg.HC.Z,217","Debugging/Raw Output",0x4000,TRUE) &&
      DebugRecord("IsRaw","KMisc.HC.Z,297","Debugging/Raw Output",0,TRUE) &&
      DebugRecord("VGAFlush","Display.HC.Z,88","Debugging/Raw Output",0,TRUE))
    checks|=2;
  if (SysDbg(!old)==old && IsSysDbg!=old && SysDbg(old)==!old && IsSysDbg==old)
    checks|=4;
  SysDbg(old);
  if (!Fs->bpt_lst) {
    // The scheduler rearms listed breakpoints on return to this task.
    PUSHFD
    CLI
    MemSet(buf,0x41,3);
    if (!BptS(buf) && buf[0]==0xCC && BptS(buf) &&
        (a=BptFind(buf)) && a->addr==buf && a->val==0x41 && !a->next)
      checks|=8;
    if (!BptS(buf+1,,FALSE) && buf[1]==0x41 &&
        (b=BptFind(buf+1)) && b->next==a && Fs->bpt_lst==b)
      checks|=16;
    if (BptR(buf,,,FALSE) && buf[0]==0x41 && BptFind(buf)==a &&
        BptR(buf) && !BptFind(buf) && !BptR(buf))
      checks|=32;
    if (!B(buf+2) && buf[2]==0xCC && B(buf+2) && buf[2]==0x41)
      checks|=64;
    BptS(buf);
    if (B2==2 && !Fs->bpt_lst && buf[0]==0x41 && !B2)
      checks|=128;
    POPFD
  }
  "Debug records %X DONE\n",checks;
}

DebugRecordsProbe;
