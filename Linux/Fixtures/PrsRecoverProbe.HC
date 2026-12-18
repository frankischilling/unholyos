// Compiler buffers from Terry A. Davis's Compiler/CMain.HC.
#ifaot
import CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
import CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#else
extern CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#endif

U0 PrDel(CAOT *a)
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


I64 PrBad(U8 *s)
{
  CCmpCtrl *cc=Fs->last_cc;
  CHashTable *t=Fs->hash_table;
  CHashFun *f=HashFind("MAlloc",t,HTT_FUN);
  CAOT *a;
  I64 err=-1,warn=-1,res=0;
  a=CmpBuf(s,,&err,&warn);
  if (!a && err>0) res|=1;
  if (!warn && cc==Fs->last_cc && Fs->hash_table==t) res|=2;
  if (f && f==HashFind("MAlloc",t,HTT_FUN)) res|=4;
  PrDel(a);
  a=CmpBuf("21*2;",,&err,&warn);
  if (a && !err && !warn && a->next_ie->type==IET_MAIN && Call(a->buf)==42) res|=8;
  PrDel(a);
  return res;
}

U0 PrsRecoverProbe()
{
  Bool old=Silent(TRUE);
  I64 res=PrBad("#exe {break;}\n1;");
  res|=PrBad("I64i PrBadFun(){asm { NOP 42 }return 3;};")<<4;
  res|=PrBad("return 1;")<<8;
  res|=PrBad("switch (1){case 3:break;case 3:break;}")<<12;
  Silent(old);
  "Prs recover %X DONE\n",res;
}
PrsRecoverProbe;
