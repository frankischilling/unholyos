// Linked statement parser from Terry A. Davis's Compiler/PrsStmt.HC.
#ifaot
import Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#else
extern Bool PrsStmt(CCmpCtrl *cc,I64 tries=0,CCodeMisc *stop=NULL,I64 flags=8);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
#endif

I64 PblockQueue()
{
  CCmpCtrl *cc=CmpCtrlNew("lock {1;lock 2;3;} 4,,5;",CCF_DONT_FREE_BUF);
  CIntermediateCode *i;
  I64 res=0,n=0,mask=0,nums=0,ends=0;
  COCInit(cc);
  Lex(cc);
  if (!PrsStmt(cc) && !cc->lock_cnt && cc->cur_i64==4) res|=1;
  if (!PrsStmt(cc,,,0) && cc->token==';') res|=2;
  if (!PrsStmt(cc) && cc->token==TK_EOF) res|=4;
  i=cc->coc.coc_head.next;
  while (i!=&cc->coc.coc_head) {
    if (i->ic_flags&ICF_LOCK) mask|=1<<n;
    if (i->ic_code==IC_IMM_I64) nums=nums*10+i->ic_data;
    if (i->ic_code==IC_END_EXP && i->ic_flags&ICF_RES_NOT_USED) ends++;
    n++;
    i=i->next;
  }
  if (mask==63) res|=8;
  if (nums==12345) res|=16;
  if (ends==5 && n==10) res|=32;
  if (i->last->next==i && i->next->last==i) res|=64;
  if (!cc->warning_cnt && !cc->error_cnt) res|=128;
  COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  return res;
}

I64 PblockBytes()
{
  CCmpCtrl *cc=CmpCtrlNew("6*7; NOP; 7+8;",CCF_DONT_FREE_BUF);
  CAOTCtrl *a=cc->aotc=CAlloc(sizeof(CAOTCtrl));
  CAOTBinBlk *b=a->bin=CAlloc(sizeof(CAOTBinBlk));
  I64 res=0,s,t,r;
  QueIns(cc,Fs->last_cc);
  COCInit(cc);
  cc->flags|=CCF_AOT_COMPILE;
  cc->aot_depth=2;
  cc->htc.hash_table_lst=cc->htc.local_hash_table=HashTableNew(16);
  cc->htc.local_hash_table->next=cc->htc.glbl_hash_table;
  a->rip=16;
  Lex(cc);
  r=LexStmt2Bin(cc,&t);
  if (r==16 && t==RT_I64) res|=1;
  s=a->rip;
  if (s>16 && !(s&7) && s==a->num_bin_U8s) res|=2;
  if (!cc->coc.coc_next && cc->coc.coc_head.next==&cc->coc.coc_head) res|=4;
  cc->htc.fun=CAlloc(sizeof(CHashFun));
  if (PrsStmt(cc,,,CMPF_ONE_ASM_INS) && cc->token==';') res|=8;
  Free(cc->htc.fun);
  cc->htc.fun=NULL;
  if (a->rip==s+1 && b->body[s]==0x90) res|=16;
  if (LexStmt2Bin(cc,&t)==INVALID_PTR && cc->cur_i64==7) res|=32;
  r=LexStmt2Bin(cc,&t);
  if (r==s+1 && a->rip>s+1 && a->rip%8==1) res|=64;
  if (cc->token==TK_EOF && !cc->error_cnt && !cc->coc.coc_next) res|=128;
  HashTableDel(cc->htc.local_hash_table);
  cc->htc.hash_table_lst=cc->htc.local_hash_table=cc->htc.glbl_hash_table;
  LinkedLstDel(b);
  Free(a);
  cc->aotc=NULL;
  cc->aot_depth=0;
  cc->flags&=~CCF_AOT_COMPILE;
  COCDel(cc,&cc->coc);
  QueRem(cc);
  CmpCtrlDel(cc);
  return res;
}

U0 PrsBlockProbe()
{
  I64 res=PblockQueue;
  res|=PblockBytes<<8;
  "Prs block %X DONE\n",res;
}
PrsBlockProbe;
