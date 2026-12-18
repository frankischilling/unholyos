// Compiler buffers from Terry A. Davis's Compiler/CMain.HC.
#ifaot
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
import CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#else
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern CAOT *CmpJoin(CCmpCtrl *cc,I64 flags,U8 *map_name=NULL,U8 drv=0);
extern CAOT *CmpBuf(U8 *buf,U8 *map_name=NULL,I64 *errors=NULL,I64 *warnings=NULL,U8 drv=0);
#endif

U0 PuDel(CAOT *a)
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


I64 PuStmt()
{
  CCmpCtrl *cc=CmpCtrlNew("6*7;8+9;",CCF_DONT_FREE_BUF);
  CLexHashTableContext old;
  CIntermediateCode *i;
  I64 res=0;
  CAOT *a;
  QueIns(cc,Fs->last_cc);
  MemCpy(&old,&cc->htc,sizeof(old));
  COCInit(cc);
  a=CmpJoin(cc,CMPF_LEX_FIRST);
  if (a && !a->buf && !a->aot_U8s && a->next_ie==&a->next_ie) res|=1;
  if (!cc->error_cnt && !cc->warning_cnt && !MemCmp(&old,&cc->htc,sizeof(old))) res|=2;
  if (!cc->aotc && !cc->aot && !cc->aot_depth && cc->token==TK_I64 && cc->cur_i64==8) res|=4;
  i=cc->coc.coc_head.next;
  if (i->ic_code==IC_IMM_I64 && i->ic_data==6 && i->next->ic_data==7) res|=8;
  if (i->next->next->ic_code==IC_MUL && cc->coc.coc_head.last->ic_code==IC_END_EXP) res|=16;
  PuDel(a);
  COCDel(cc,&cc->coc);
  if (ExeCmdLine(cc)==17 && cc->token==TK_EOF) res|=32;
  if (Fs->answer==17 && Fs->answer_type==RT_I64 && !cc->pmt_line) res|=64;
  if (Fs->last_cc==cc && !cc->error_cnt) res|=128;
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

I64 PuStream()
{
  I64 res=0,err=-1,warn=-1;
  CCmpCtrl *save=Fs->last_cc;
  CAOT *a=CmpBuf("#ifaot\n"
      "#exe {StreamPrint(\"%d;\",6*7);}\n"
      "#else\n100;\n#endif\n"
      "#if 3*7==21\n"
      "#assert 1\n"
      "13+4;\n#else\n101;\n#endif\n"
      "#exe {StreamPrint(\"%d;\",18*2);}\n",,&err,&warn);
  CAOTImportExport *i;
  if (Fs->last_cc==save && !err && !warn) res|=1;
  if (!a) return res;
  if (!a->abss && !a->heap_glbls && !(a->aot_U8s&7)) res|=2;
  i=a->next_ie;
  if (i->type==IET_MAIN && !i->rip && Call(a->buf)==42) res|=4;
  if (i->next->type==IET_MAIN && Call(a->buf+i->next->rip)==17) res|=8;
  if (a->last_ie->type==IET_MAIN && Call(a->buf+a->last_ie->rip)==36) res|=16;
  if (i->next->next==a->last_ie && i->next->last==i) res|=32;
  if (i->next->rip>0 && i->next->rip<a->last_ie->rip) res|=64;
  if (!a->last_ie->str && !i->aot && i->last==a->last_ie->next) res|=128;
  PuDel(a);
  return res;
}

U0 PrsUnitProbe()
{
  I64 res=PuStmt;
  res|=PuStream<<8;
  "Prs unit %X DONE\n",res;
}
PrsUnitProbe;
