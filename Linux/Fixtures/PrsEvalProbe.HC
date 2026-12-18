// Compiler buffers from Terry A. Davis's Compiler/CMain.HC.
#ifaot
import CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#else
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#endif

U0 PvDel(CAOT *a)
{
  CAOTImportExport *ie;
  if (!a) return;
  while ((ie=a->next_ie)!=&a->next_ie) {
    QueRem(ie);
    Free(ie->str);
    Free(ie->src_link);
    Free(ie);
  }
  LinkedLstDel(a->abss);
  Free(a->buf);
  QueRem(a);
  Free(a);
}


I64 PvStream()
{
  I64 err=-1,warn=-1,res=0;
  CCmpCtrl *old=Fs->last_cc;
  CAOT *a=CmpBuf("#define PV_LOCAL 14\n"
      "#exe {StreamPrint(\"%d;\",StreamExePrint(\"PV_LOCAL*%d;\",3));}\n"
      "#exe {StreamPrint(\"%d;\",StreamExePrint(\"%d+PV_LOCAL;\",21));}\n"
      "PV_LOCAL;\n",,&err,&warn);
  CAOTImportExport *i;
  if (!err && !warn && Fs->last_cc==old) res|=1;
  if (!a) return res;
  if (a->buf && !a->abss && !a->heap_glbls) res|=2;
  i=a->next_ie;
  if (i->type==IET_MAIN && !i->rip && Call(a->buf)==42) res|=4;
  if (i->next->type==IET_MAIN && Call(a->buf+i->next->rip)==35) res|=8;
  if (a->last_ie->type==IET_MAIN && Call(a->buf+a->last_ie->rip)==14) res|=16;
  if (i->next->next==a->last_ie && i->next->last==i) res|=32;
  if (!HashFind("PV_LOCAL",Fs->hash_table,HTT_DEFINE_STR)) res|=64;
  PvDel(a);
  if (ExePrint2("2+%d;",40)==42 && Fs->last_cc==old) res|=128;
  return res;
}

I64 PvCatch()
{
  I64 res=0;
  CCmpCtrl *old=Fs->last_cc,*child;
  Bool quiet=Silent(TRUE);
  if (!ExePutS("throw('Break',TRUE);")) res|=1;
  if (Fs->last_cc==old && Fs->except_ch=='Break') res|=2;
  try {
    ExePutS2("throw('PvTest',TRUE);");
  } catch {
    if (Fs->except_ch=='PvTest') res|=4;
    Fs->catch_except=TRUE;
    child=Fs->last_cc;
    if (child!=old) {
      if (child->last==old && child->next==&Fs->next_cc) res|=8;
      if (child->flags&CCF_DONT_FREE_BUF && !child->error_cnt) res|=16;
      QueRem(child);
      CmpCtrlDel(child);
    }
  }
  Silent(quiet);
  if (Fs->last_cc==old) res|=32;
  if (ExePutS2("42;")==42 && Fs->answer==42) res|=64;
  if (Fs->last_cc==old && Fs->answer_type==RT_I64) res|=128;
  return res;
}

U0 PrsEvalProbe()
{
  I64 res=PvStream;
  res|=PvCatch<<8;
  "Prs eval %X DONE\n",res;
}
PrsEvalProbe;
