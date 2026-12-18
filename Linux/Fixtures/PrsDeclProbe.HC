// Linked parser records from Terry A. Davis's Compiler/PrsVar.HC and PrsStmt.HC.
#ifaot
import CHashClass *PrsClass(CCmpCtrl *cc,I64 keyword,I64 flags,Bool ext);
import CHashFun *PrsFunJoin(CCmpCtrl *cc,CHashClass *c,U8 *name,I64 flags);
import U0 PrsVarLst(CCmpCtrl *cc,CHashClass *c,I64 mode,I64 origin=0);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#else
extern CHashClass *PrsClass(CCmpCtrl *cc,I64 keyword,I64 flags,Bool ext);
extern CHashFun *PrsFunJoin(CCmpCtrl *cc,CHashClass *c,U8 *name,I64 flags);
extern U0 PrsVarLst(CCmpCtrl *cc,CHashClass *c,I64 mode,I64 origin=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#endif

I64 PdClass()
{
  CCmpCtrl *cc=CmpCtrlNew("PdBase {U8 tag; I64 arr[1+1][3] val 7*6 tag \"abc\";};"
        "PdRec:PdBase {union {U16 lo; I64 word;} U8 *ptr; I64 (*cb)(I64 x);};"
        "PdAlt {I64 x; U8 bytes[16];};",CCF_DONT_FREE_BUF);
  CHashClass *a,*b,*u;
  CMemberLst *m;
  I64 res=0;
  Lex(cc);
  a=PrsClass(cc,4,1,FALSE);
  if (a->size==49 && a->member_cnt==2 && a->type&HTF_PUBLIC && cc->token==';') res|=1;
  m=a->member_lst_and_root;
  if (!m->offset && m->size==1 && !StrCmp(m->str,"tag")) res|=2;
  m=m->next;
  if (m->offset==1 && m->size==48 && m->dim.total_cnt==6 && !m->next) res|=4;
  if (m->dim.next->cnt==2 && m->dim.next->total_cnt==3 && m->dim.next->next->cnt==3) res|=8;
  if (MemberMetaData("val",m)==42 && !StrCmp(MemberMetaData("tag",m),"abc")) res|=16;
  Lex(cc);
  b=PrsClass(cc,4,0,FALSE);
  if (b->base_class==a && b->size==73 && b->member_cnt==4) res|=32;
  if (MemberFind("lo",b)->offset==49 && MemberFind("word",b)->offset==49) res|=64;
  m=MemberFind("ptr",b);
  if (m->offset==57 && m->size==8 && m->member_class==cmp.internal_types[RT_U8]+1) res|=128;
  m=MemberFind("cb",b);
  if (m->fun_ptr && m->flags&MLF_FUN && m->offset==65 && m->fun_ptr->ptr_stars_cnt==1) res|=256;
  if (m->fun_ptr[-1].arg_cnt==1 && m->fun_ptr[-1].return_class==HashFind("I64",cc->htc.hash_table_lst,HTT_CLASS)) res|=512;
  Lex(cc);
  u=PrsClass(cc,2,0,FALSE);
  if (u->size==16 && !u->member_lst_and_root->next->offset) res|=1024;
  if (!cc->error_cnt && !cc->warning_cnt && cc->token==';') res|=2048;
  HashRemDel(u,cc->htc.glbl_hash_table);
  HashRemDel(b,cc->htc.glbl_hash_table);
  HashRemDel(a,cc->htc.glbl_hash_table);
  CmpCtrlDel(cc);
  return res;
}

I64 PdFun()
{
  CCmpCtrl *cc=CmpCtrlNew("(I64 aa,U8 *bb=\"hi\",F64 xx=3,...);"
         "(I64 aa,I64 bb=9);(I64 aa,I64 bb=9);"
         "U8 a1; I32 a2; I64 a3[2]; U16 a4=3; end",CCF_DONT_FREE_BUF);
  CHashFun *f,*g;
  CMemberLst *m;
  I64 res=0;
  COCInit(cc);
  Lex(cc);
  f=PrsFunJoin(cc,cmp.internal_types[RT_I64],StrNew("PdArgs"),1);
  if (cc->token==';' && f->arg_cnt==3 && f->member_cnt==3 && !f->size) res|=1;
  if (f->flags&0x4000 && !(f->flags&0x8000) && f->type&HTF_PUBLIC) res|=2;
  m=f->member_lst_and_root;
  if (!StrCmp(m->str,"aa") && m->offset==16 && m->size==8) res|=4;
  m=m->next;
  if (m->offset==24 && m->flags&MLF_STR_DFT_AVAILABLE && !StrCmp(m->dft_val,"hi")) res|=8;
  m=m->next;
  if (m->offset==32 && m->flags&MLF_DFT_AVAILABLE && m->dft_val(F64)==3.0) res|=16;
  m=m->next;
  if (m->offset==40 && m->flags==16 && !StrCmp(m->str,"argc")) res|=32;
  m=m->next;
  if (m->offset==48 && m->flags==16 && !StrCmp(m->str,"argv") && m->dim.total_cnt==127) res|=64;
  if (!m->next && m->dim.next->cnt==127 && m->dim.next->total_cnt==1) res|=128;
  HashRemDel(f,cc->htc.glbl_hash_table);
  Lex(cc);
  f=PrsFunJoin(cc,cmp.internal_types[RT_I64],StrNew("PdJoin"),0);
  if (f->arg_cnt==2 && f->flags&0x8000 && f->used_reg_mask && f->clobbered_reg_mask) res|=256;
  f->use_cnt=3;
  Lex(cc);
  g=PrsFunJoin(cc,cmp.internal_types[RT_I64],StrNew("PdJoin"),1);
  if (f==g && f->arg_cnt==2 && f->type&HTF_PUBLIC && f->last_in_member_lst->dft_val==9) res|=512;
  cc->htc.fun=cc->htc.local_var_lst=f;
  Lex(cc);
  PrsVarLst(cc,f,0x100);
  if (f->size==-1 && f->last_in_member_lst->offset==-1) res|=1024;
  PrsVarLst(cc,f,0x100);
  if (f->size==-8 && f->last_in_member_lst->offset==-8) res|=2048;
  PrsVarLst(cc,f,0x100);
  if (f->size==-24 && f->last_in_member_lst->size==16) res|=4096;
  PrsVarLst(cc,f,0x100);
  if (f->size==-26 && !f->last_in_member_lst->use_cnt && f->member_cnt==6) res|=8192;
  if (cc->coc.coc_head.last->ic_code==IC_END_EXP && cc->token==TK_IDENT) res|=16384;
  if (!cc->error_cnt && !cc->warning_cnt && !StrCmp(cc->cur_str,"end")) res|=32768;
  cc->htc.fun=cc->htc.local_var_lst=NULL;
  HashRemDel(f,cc->htc.glbl_hash_table);
  COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  return res;
}

U0 PrsDeclProbe()
{
  I64 res=PdClass;
  res|=PdFun<<12;
  "Prs decl %X DONE\n",res;
}
PrsDeclProbe;
