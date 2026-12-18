// Compiler buffers from Terry A. Davis's Compiler/CMain.HC.
#ifaot
import CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
import CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#else
extern CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#endif

U0 PbDel(CAOT *a)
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


CAOTImportExport *PbFind(CAOT *a,U8 *s)
{
  CAOTImportExport *ie;
  if (!a) return NULL;
  ie=a->next_ie;
  while (ie!=&a->next_ie) {
    if (ie->str && !StrCmp(ie->str,s)) return ie;
    ie=ie->next;
  }
  return NULL;
}

I64 PbFunctions()
{
  I64 err=-1,warn=-1,n=0,res=0,i;
  I64 (*fn)(I64);
  CCmpCtrl *before=Fs->last_cc;
  CAOT *a=CmpBuf("extern I64i PbDbl(I64i n);"
    "I64i PbFirst(I64i x){return PbDbl(x)+2;};"
    "I64i PbDbl(I64i n){return 2*n;};"
    "PbFirst(20);PbDbl(7);",,&err,&warn);
  CAOTImportExport *f=PbFind(a,"PbFirst"),*g=PbFind(a,"PbDbl"),*ie;
  if (!a) return 0;
  if (!err && !warn && before==Fs->last_cc) res|=1;
  if (f && !f->rip && f->type==IET_REL32_EXPORT && f->aot==a) res|=2;
  if (g && g->rip>0 && !(g->rip&7) && g->src_link && g->aot==a) res|=4;
  if (!a->abss && !a->heap_glbls && !(a->aot_U8s&7)) res|=8;
  if (f && g) {
    fn=a->buf+f->rip;
    for (i=-64;i<64;i++)
      if ((*fn)(i)==i*2+2) n++;
    if (n==128) res|=16;
  }
  ie=a->next_ie;
  if (ie->type==IET_MAIN && !ie->aot && !ie->str && Call(a->buf+ie->rip)==42) res|=32;
  ie=ie->next;
  if (ie->type==IET_MAIN && !ie->aot && !ie->str && Call(a->buf+ie->rip)==14) res|=64;
  if (ie->next->next==a->last_ie && !HashFind("PbDbl",Fs->hash_table,HTT_FUN)) res|=128;
  PbDel(a);
  return res;
}

I64 PbAsm()
{
  I64 res=0,err=-1,warn=-1;
  I64 (*fn)(I64);
  CAOT *a=CmpBuf("I64i PbStack(I64i noreg n){asm { ADD U64 &n[RBP],7 }"
      "SHL U64 &n[RBP],1; return n;}; 18+24;",,&err,&warn);
  CAOTImportExport *f=PbFind(a,"PbStack");
  if (!a) return 0;
  if (!err && !warn && f && !f->rip) res|=1;
  if (a->next!=a && a->last!=a->next && a->next->next==a->last) res|=2;
  if (a->next->parent_aot==a && a->last->parent_aot==a) res|=4;
  if (a->next->rip>0 && a->last->rip>a->next->rip && a->last->rip==a->last->rip2) res|=8;
  if (f) {
    fn=a->buf+f->rip;
    if ((*fn)(14)==42 && (*fn)(-8)==-2) res|=16;
  }
  if (a->next_ie->type==IET_MAIN && Call(a->buf+a->next_ie->rip)==42) res|=32;
  if (a->next->buf==a->last->buf && !a->abss) res|=64;
  if (!a->parent_aot && !a->rip && !a->rip2) res|=128;
  QueDel(a);
  PbDel(a);
  return res;
}

U0 PrsBufProbe()
{
  I64 res=PbFunctions;
  res|=PbAsm<<8;
  "Prs buf %X DONE\n",res;
}
PrsBufProbe;
