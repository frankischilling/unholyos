// Compiler buffers from Terry A. Davis's Compiler/CMain.HC.
#ifaot
import CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
import CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#else
extern CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#endif

U0 PlDel(CAOT *a)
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


CAOTImportExport *PlFind(CAOT *a,U8 *s)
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

I64 PlImports(Bool wide)
{
  CCmpCtrl *cc=CmpCtrlNew("_import _PL_FUN I64i PlUse(I64i n);"
      "import I64i PlData; import I64i PlUnused;"
      "I64i PlCalls(I64i n){return PlUse(n)+PlUse(PlData);};",CCF_DONT_FREE_BUF);
  CLexHashTableContext old;
  CAOT *a;
  CAOTImportExport *f,*g,*h;
  I64 res=0,ty=IET_REL_I32,op=0xE8;
  if (wide) {ty=IET_IMM_I64;op=0xBB;}
  QueIns(cc,Fs->last_cc);
  MemCpy(&old,&cc->htc,sizeof(old));
  cc->flags|=CCF_AOT_COMPILE;
  BEqu(&cc->opts,OPTf_USE_IMM64,wide);
  a=CmpJoin(cc,CMPF_LEX_FIRST);
  if (a && !cc->error_cnt && !cc->warning_cnt && cc->token==TK_EOF) res|=1;
  if (!MemCmp(&old,&cc->htc,sizeof(old)) && !cc->aot_depth && !cc->aot && !cc->aotc) res|=2;
  QueRem(cc);
  CmpCtrlDel(cc);
  if (!a) return res;
  f=PlFind(a,"_PL_FUN");
  g=PlFind(a,"PlData");
  h=PlFind(a,"PlCalls");
  if (h && h->type==IET_REL32_EXPORT && h->src_link && !h->rip) res|=4;
  if (g && g->type==IET_IMM_U32 && !g->aot && a->buf[g->rip-1]==0xB8) res|=8;
  if (f && f->type==ty && !f->aot) {
    res|=16;
    if (!f->next->str && f->next->type==f->type && f->rip>f->next->rip) res|=32;
    if (a->buf[f->rip-1]==op && !a->buf[f->rip]) res|=64;
  }
  if (!PlFind(a,"PlUnused") && !PlFind(a,"PlUse") && !a->abss) res|=128;
  PlDel(a);
  return res;
}

I64 PlHeap()
{
  CCmpCtrl *cc=CmpCtrlNew("I64i PlBlock[3]; I64i PlCount; I64i PlRead(){"
            "return PlBlock[2]+PlCount;};",CCF_DONT_FREE_BUF);
  CAOT *a;
  CAOTHeapGlbl *h,*j;
  I64 res=0;
  QueIns(cc,Fs->last_cc);
  cc->flags|=CCF_AOT_COMPILE;
  Bts(&cc->opts,OPTf_GLBLS_ON_DATA_HEAP);
  a=CmpJoin(cc,CMPF_LEX_FIRST);
  if (a && !cc->error_cnt && !cc->warning_cnt && cc->token==TK_EOF) res|=1;
  QueRem(cc);
  CmpCtrlDel(cc);
  if (!a) return res;
  if (a->next_ie==a->last_ie && PlFind(a,"PlRead") && !a->abss) res|=2;
  h=a->heap_glbls;
  if (h && !StrCmp(h->str,"PlCount") && h->size==8) res|=4;
  if (h && h->references && !h->references->next) {
    res|=8;
    if (!*(a->buf+h->references->rip)(I64 *)) res|=16;
  }
  if (h && (j=h->next) && !j->next && !StrCmp(j->str,"PlBlock") && j->size==24) {
    res|=32;
    if (j->references && !j->references->next) {
      res|=64;
      if (h->references && j->references->rip<h->references->rip) res|=128;
    }
  }
  while (h) {
    j=h->next;
    LinkedLstDel(h->references);
    Free(h->str);
    Free(h);
    h=j;
  }
  PlDel(a);
  return res;
}

U0 PrsLinkProbe()
{
  I64 res=PlImports(FALSE);
  res|=PlImports(TRUE)<<8;
  res|=PlHeap<<16;
  "Prs link %X DONE\n",res;
}
PrsLinkProbe;
