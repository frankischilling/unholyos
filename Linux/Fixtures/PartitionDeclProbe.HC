// Terry A. Davis's Adam/ABlkDev/DskPrt.HC and Mount.HC.
Bool PartitionSymbol(U8 *name,I64 type,I64 line,Bool pub=FALSE,I64 addr=0,I64 cnt=0)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,type);
  CHashFun *f=sym;
  U8 *file="DskPrt",*src,*plain,
     *idx="Install;File/Cmd Line (Typically);Cmd Line (Typically)";
  I64 flags=1<<Ff_DOT_DOT_DOT;
  Bool ok;
  if (addr && line!=13) {
    file="Mount";
    idx="Install;File/Cmd Line (Typically);Cmd Line (Typically);";
    flags=1<<Ff_RET1;
  }
  src=MStrPrint("/Adam/ABlkDev/%s.HC.Z,%d",file,line);
  plain=MStrPrint("/Adam/ABlkDev/%s.HC,%d",file,line);
  ok=sym && !!(sym->type&HTF_PUBLIC)==pub &&
        sym->idx && !StrCmp(sym->idx,idx) &&
        sym->src_link && (StrMatch(src,sym->src_link) || StrMatch(plain,sym->src_link));
  if (ok && addr)
    ok=f->exe_addr==addr && f->arg_cnt==cnt && !f->import_name &&
        f->flags==flags;
  Free(plain);
  Free(src);
  return ok;
}

I64 PartitionError(I64 which)
{
  CDrv *dv=Fs->cur_dv;
  I64 tag=0;
  try {
    switch (which) {
      case 0: Unmount('?'); break;
      case 1: Fs->cur_dv=NULL; MountFile("X:/Invalid"); break;
      case 2: MountFile("X:/Folder%d/Image"); break;
      case 3: MountFile("X:/Image%s.ISO.C"); break;
    }
  } catch {
    Fs->cur_dv=dv;
    tag=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Fs->cur_dv=dv;
  return tag;
}

U0 PartitionDeclProbe()
{
  I64 bits=0;
  CPlannedDrv a,b;
  if (PartitionSymbol("ROUND_DRV_TO",HTT_DEFINE_STR,3) &&
        ROUND_DRV_TO==16065 && !StrCmp(Define("ROUND_DRV_TO"),"(63*255)")) bits|=1;
  if (PartitionSymbol("DRV_HEADER",HTT_DEFINE_STR,4) &&
        DRV_HEADER==63 && !StrCmp(Define("DRV_HEADER"),"63")) bits|=2;
  if (PartitionSymbol("CPlannedDrv",HTT_CLASS,6) && sizeof(CPlannedDrv)==25 &&
        !offset(CPlannedDrv.next) && offset(CPlannedDrv.last)==8 &&
        offset(CPlannedDrv.size)==16 && offset(CPlannedDrv.pri)==24) bits|=4;
  a.next=&b;
  b.last=&a;
  b.size=ROUND_DRV_TO-DRV_HEADER;
  a.pri=TRUE;
  if (a.next->size==16002 && a.next->last->pri) bits|=8;
  if (PartitionSymbol("DskPrt",HTT_FUN,13,TRUE,&DskPrt,1)) bits|=16;
  if (PartitionSymbol("Mount2",HTT_FUN,2,FALSE,&Mount2,3)) bits|=32;
  if (PartitionSymbol("Mount",HTT_FUN,138,TRUE,&Mount,1)) bits|=64;
  if (PartitionSymbol("Unmount",HTT_FUN,143,TRUE,&Unmount,1)) bits|=128;
  if (PartitionSymbol("MountFile",HTT_FUN,148,TRUE,&MountFile,1)) bits|=256;
  if (PartitionError(0)=='Drv') bits|=512;
  if (PartitionError(1)=='Drv') bits|=1024;
  if (PartitionError(2)=='StrPrint') bits|=2048;
  if (PartitionError(3)=='StrPrint') bits|=4096;
  DocClear(,TRUE);
  "Partition declarations %X DONE\n",bits;
}

PartitionDeclProbe;
