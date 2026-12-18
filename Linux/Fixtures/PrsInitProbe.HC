// Linked initializers from Terry A. Davis's Compiler/PrsVar.HC.
#ifaot
import U0 PrsGlblInit(CCmpCtrl *cc,CHashGlblVar *g,I64 pass);
import U0 PrsStaticInit(CCmpCtrl *cc,CMemberLst *m,I64 pass);
import U0 PrsArrayDims(CCmpCtrl *cc,I64 mode,CArrayDim *d);
import CHashClass *PrsClass(CCmpCtrl *cc,I64 keyword,I64 flags,Bool ext);
#else
extern U0 PrsGlblInit(CCmpCtrl *cc,CHashGlblVar *g,I64 pass);
extern U0 PrsStaticInit(CCmpCtrl *cc,CMemberLst *m,I64 pass);
extern U0 PrsArrayDims(CCmpCtrl *cc,I64 mode,CArrayDim *d);
extern CHashClass *PrsClass(CCmpCtrl *cc,I64 keyword,I64 flags,Bool ext);
#endif

I64 PiArray()
{
  CCmpCtrl *cc=CmpCtrlNew("[][2]={{1,2},{3,4},{5,6}};[4]=\"abcd\";[]=\"a\" \"bc\";",
                          CCF_DONT_FREE_BUF);
  CHashGlblVar *g=CAlloc(sizeof(CHashGlblVar));
  CMemberLst *m=CAlloc(sizeof(CMemberLst));
  I64 res=0;
  U16 *p;
  Lex(cc);
  PrsArrayDims(cc,0,&g->dim);
  if (!g->dim.total_cnt && !g->dim.next->cnt && g->dim.next->total_cnt==2) res|=1;
  g->dim.next->cnt=-1;
  g->data_addr=MAlloc(1);
  g->var_class=cmp.internal_types[RT_U16];
  LexPush(cc);
  Lex(cc);
  PrsGlblInit(cc,g,1);
  LexPopNoRestore(cc);
  p=g->data_addr;
  if (g->dim.next->cnt==3 && g->dim.total_cnt==6 && cc->token==';') res|=2;
  if (p[0]==1 && p[1]==2 && p[2]==3 && p[3]==4 && p[4]==5 && p[5]==6) res|=4;
  Free(p);
  LinkedLstDel(g->dim.next);
  Lex(cc);
  PrsArrayDims(cc,0,&m->dim);
  m->static_data=CAlloc(8);
  m->member_class=cmp.internal_types[RT_U8];
  LexPush(cc);
  Lex(cc);
  PrsStaticInit(cc,m,2);
  LexPopNoRestore(cc);
  if (m->dim.total_cnt==4 && !StrCmp(m->static_data,"abcd") && cc->token==';') res|=8;
  Free(m->static_data);
  LinkedLstDel(m->dim.next);
  Lex(cc);
  PrsArrayDims(cc,0,&m->dim);
  m->dim.next->cnt=-1;
  m->static_data=MAlloc(1);
  LexPush(cc);
  Lex(cc);
  PrsStaticInit(cc,m,1);
  LexPopNoRestore(cc);
  if (m->dim.total_cnt==4 && m->dim.next->cnt==4) res|=16;
  if (!StrCmp(m->static_data,"abc") && cc->token==';') res|=32;
  Free(m->static_data);
  LinkedLstDel(m->dim.next);
  if (!cc->error_cnt && !cc->warning_cnt) res|=64;
  if (Lex(cc)==TK_EOF) res|=128;
  Free(m);
  Free(g);
  CmpCtrlDel(cc);
  return res;
}

I64 PiRecord()
{
  CCmpCtrl *cc=CmpCtrlNew("PiTmp {U8 x; F64 y; I32 z; U16 w;}={257,7,-3.75,6*9};",
                          CCF_DONT_FREE_BUF);
  CHashGlblVar *g=CAlloc(sizeof(CHashGlblVar));
  U8 *p=g->data_addr=CAlloc(24);
  I64 res=0;
  Lex(cc);
  g->var_class=PrsClass(cc,4,0,FALSE);
  if (cc->token=='=' && g->var_class->size==15) res|=1;
  LexPush(cc);
  Lex(cc);
  PrsGlblInit(cc,g,2);
  LexPopNoRestore(cc);
  if (p[0]==1) res|=2;
  if (*((p+1)(F64 *))==7.0) res|=4;
  if (*((p+9)(I32 *))==-3) res|=8;
  if (*((p+13)(U16 *))==54 && !p[15]) res|=16;
  if (!cc->error_cnt && cc->token==';') res|=32;
  HashRemDel(g->var_class,cc->htc.glbl_hash_table);
  Free(g);
  Free(p);
  CmpCtrlDel(cc);
  return res;
}

I64 PiString()
{
  CCmpCtrl *cc=CmpCtrlNew("=\"hello\" \"!\";",CCF_DONT_FREE_BUF);
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CHashGlblVar *g=CAlloc(sizeof(CHashGlblVar));
  I64 res=0,*p=CAlloc(8);
  ctrl->bin=CAlloc(sizeof(CAOTBinBlk));
  ctrl->rip=32;
  cc->aotc=ctrl;
  cc->flags|=CCF_AOT_COMPILE;
  g->var_class=cmp.internal_types[RT_U8]+1;
  g->data_addr=p;
  g->data_addr_rip=12;
  Lex(cc);
  LexPush(cc);
  LexPush(cc);
  Lex(cc);
  PrsGlblInit(cc,g,1);
  LexPopNoRestore(cc);
  if (ctrl->rip==32 && !ctrl->abss && !*p && cc->token==';') res|=1;
  LexPopRestore(cc);
  LexPush(cc);
  Lex(cc);
  PrsGlblInit(cc,g,2);
  LexPopNoRestore(cc);
  if (ctrl->rip==39 && ctrl->num_bin_U8s==39 && *p==32) res|=2;
  if (!StrCmp(ctrl->bin->body+32,"hello!")) res|=4;
  if (ctrl->abss && !ctrl->abss->next && ctrl->abss->rip==12) res|=8;
  if (ctrl->abss && ctrl->abss->type==AAT_ADD_U64) res|=16;
  if (!cc->error_cnt && cc->flags&CCF_AOT_COMPILE && cc->token==';') res|=32;
  cc->aotc=NULL;
  cc->flags&=~CCF_AOT_COMPILE;
  LinkedLstDel(ctrl->bin);
  LinkedLstDel(ctrl->abss);
  Free(ctrl);
  Free(g);
  Free(p);
  CmpCtrlDel(cc);
  return res;
}

U0 PrsInitProbe()
{
  I64 res=PiArray;
  res|=PiRecord<<8;
  res|=PiString<<14;
  "Prs init %X DONE\n",res;
}
PrsInitProbe;
