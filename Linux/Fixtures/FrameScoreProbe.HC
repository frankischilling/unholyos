// Exercise the linked frame scoring in Terry A. Davis's Compiler/OptPass3.HC.
extern CIntermediateCode *ICAdd(CCmpCtrl *cc,I64 op,I64 arg,CHashClass *c,I64 flags=0);
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern U0 OptPass3(CCmpCtrl *cc,COptReg *regs);

CIntermediateCode *ScoreNode(CCmpCtrl *cc,I64 op,I64 data=0)
{
  CIntermediateCode *i=ICAdd(cc,op,data,cmp.internal_types[RT_I64]);
  MemSet(&i->arg1,0,3*sizeof(CICArg)+1);
  i->t.arg1_class=i->t.arg2_class=i->ic_class;
  i->t.arg1_tree=i->last->last;
  i->t.arg2_tree=i->last;
  return i;
}

U0 ScoreSlot(CCmpCtrl *cc,I64 offset,Bool load=TRUE)
{
  ScoreNode(cc,IC_RBP);
  ScoreNode(cc,IC_IMM_I64,offset);
  ScoreNode(cc,IC_ADD);
  if (load)
    ScoreNode(cc,IC_DEREF);
  ScoreNode(cc,IC_END_EXP);
}

I64 ScoreFrame(I64 count,I64 mode)
{
  CCmpCtrl *cc=CmpCtrlNew;
  COptReg r[16];
  CHashFun *f=CAlloc(sizeof(CHashFun));
  CMemberLst *m=CAlloc(count*sizeof(CMemberLst));
  I64 i,j,k,res=0,mask=0;
  Bool valid=TRUE;
  cc->ps=CAlloc(sizeof(CPrsStk));
  cc->opts=0;
  cc->pass=3;
  COCInit(cc);
  cc->htc.fun=f;
  f->member_cnt=count;
  f->member_lst_and_root=m;
  for (i=0;i<count;i++) {
    if (i+1<count) m[i].next=m+i+1;
    m[i].str="Score";
    m[i].size=8;
    m[i].offset=-8*(i+1);
    m[i].reg=REG_UNDEF;
    m[i].member_class=cmp.internal_types[RT_I64];
  }
  if (mode==2) {
    m[0].offset=16;
    m[1].offset=24;
    m[2].offset=-8;
    m[3].offset=-16;
    m[4].offset=-7;
    m[5].offset=-16;
    m[6].offset=23;
    m[7].offset=-80;
    for (i=0;i<count;i++)
      for (j=0;j<=i;j++)
        ScoreSlot(cc,m[i].offset);
    ScoreSlot(cc,31,FALSE);
    ScoreSlot(cc,-9,FALSE);
  } else if (mode==1) {
    // A LEA belongs to the first containing member. A load belongs to
    // the first member starting there, even inside another member.
    m[0].offset=m[1].offset-4;
    m[0].size=12;
    m[2].offset=m[1].offset;
    m[3].offset=16;
    m[4].offset=16+256;
    m[6].reg=REG_NONE;
    for (i=0;i<12;i++) {
      ScoreSlot(cc,m[1].offset);
      ScoreSlot(cc,m[3].offset);
      ScoreSlot(cc,m[4].offset);
      ScoreSlot(cc,m[5].offset);
      ScoreSlot(cc,m[6].offset);
      ScoreSlot(cc,m[7].offset);
    }
    ScoreSlot(cc,m[4].offset+1,FALSE);
    ScoreSlot(cc,m[7].offset+7,FALSE);
    ScoreSlot(cc,2048);
  } else {
    for (i=0;i<256;i++) {
      k=(i*5+i/11)%count;
      ScoreSlot(cc,m[k].offset);
    }
    ScoreSlot(cc,m[0].offset+2,FALSE);
  }
  OptPass3(cc,r);
  for (i=0;i<16;i++)
    if (r[i].m) {
      j=r[i].m-m;
      if (j<0 || j>=count || r[i].offset!=m[j].offset || m[j].reg!=i ||
          !(f->used_reg_mask&(1<<i))) valid=FALSE;
      mask|=1<<i;
      res=res*257+j+1;
    } else if (r[i].offset!=I64_MAX)
      valid=FALSE;
  res^=mask<<48;
  if (!valid || mask!=f->used_reg_mask || cc->ps->ptr || cc->ps->ptr2) res=-1;
  cc->htc.fun=NULL;
  COCDel(cc,&cc->coc);
  CmpCtrlDel(cc);
  Free(m);
  Free(f);
  return res;
}

"Frame scores %X %X %X\n",ScoreFrame(4,0),ScoreFrame(48,0),ScoreFrame(256,0);
"Overlap %X %X DONE\n",ScoreFrame(8,1),ScoreFrame(8,2);
