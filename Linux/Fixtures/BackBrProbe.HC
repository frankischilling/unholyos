// Floating-point emission from Terry A. Davis's Compiler/BackFB.HC.
#ifaot
import U0 COCInit(CCmpCtrl *cc);
import U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
import U0 ICFCmpAndBranch(CCmpCtrl *cc,CIntermediateCode *i,I64 rip,I64 us,I64 rev,U8 *buf,I64 rip2);
#else
extern U0 COCInit(CCmpCtrl *cc);
extern U0 COCDel(CCmpCtrl *cc,CCodeCtrl *coc);
extern U0 ICFCmpAndBranch(CCmpCtrl *cc,CIntermediateCode *i,I64 rip,I64 us,I64 rev,U8 *buf,I64 rip2);
#endif

U0 FbrReset(CCmpCtrl *cc,CIntermediateCode *i)
{
  i->ic_last_start=-1;
  i->ic_cnt=0;
  i->ic_flags=ICF_CODE_FINAL;
  cc->cur_ic_float_op_num=0;
}

U0 FbrArg(CICArg *a,I64 j)
{
  a->type=MDF_IMM+RT_F64;
  a->reg=0;
  a->disp=0;
  if (j==1) a->disp=0x3FF0000000000000;
  if (j==2) a->disp=0x4008000000000000;
  if (j==3) {
    a->type=MDF_REG+RT_F64;
    a->reg=9;
  }
  if (j==4) {
    a->type=MDF_DISP+RT_F64;
    a->reg=5;
    a->disp=-16;
  }
  if (j==5) {
    a->type=MDF_RIP_DISP32+RT_F64;
    a->disp=0x1337;
  }
  if (j==6) a->type=MDF_STK+RT_F64;
}

U64 FbrSweep(CCmpCtrl *cc,CIntermediateCode *i,CCodeMisc *lb,Bool final,Bool stack)
{
  U64 h=0xCBF29CE484222325;
  I64 j,k,n;
  U8 *buf=NULL;
  if (final) buf=0x300;
  for (n=0;n<64;n++)
    for (j=0;j<49;j++) {
      // BackFB.HC reads the previous r2 for FLDZ and FLD1 after POP_CMP.
      // Exercise both the saved stack operand and a frame operand.
      if ((n&15)==8 && j<14) {
        FbrReset(cc,i);
        FbrArg(&i->arg1,4);
        FbrArg(&i->arg2,4-stack);
        lb->addr=0x1000;
        ICFCmpAndBranch(cc,i,0x1000,0x72820F,0x77870F,buf,0x900);
      }
      FbrReset(cc,i);
      FbrArg(&i->arg1,j%7);
      FbrArg(&i->arg2,j/7);
      if (n&1) i->ic_flags|=1<<ICf_DONT_PUSH_FLOAT0;
      if (n&2) i->ic_flags|=ICF_ALT_TEMPLATE;
      if (n&4) i->ic_flags|=ICF_PUSH_CMP;
      if (n&8) i->ic_flags|=ICF_POP_CMP;
      if (n&16) i->ic_flags|=ICF_SHORT_JMP;
      lb->flags=0;
      if (n&32) lb->flags=CMF_POP_CMP;
      lb->addr=0x1000+j*9-170;
      ICFCmpAndBranch(cc,i,0x1000,0x72820F,0x77870F,buf,0x900);
      h=(h^i->ic_cnt)*0x100000001B3;
      for (k=0;k<i->ic_cnt;k++)
        h=(h^i->ic_body[k])*0x100000001B3;
    }
  return h;
}

I64 FbrLimits(CCmpCtrl *cc,CIntermediateCode *i,CCodeMisc *lb)
{
  I64 n,res=0;
  FbrReset(cc,i);
  FbrArg(&i->arg1,0);
  FbrArg(&i->arg2,1);
  lb->flags=0;
  lb->addr=INVALID_PTR;
  ICFCmpAndBranch(cc,i,0x500,0x72820F,0x77870F,NULL,0);
  if (!(i->ic_flags&ICF_SHORT_JMP)) res|=1;
  n=i->ic_cnt-6;
  FbrReset(cc,i);
  lb->addr=0x500+n+2-128;
  ICFCmpAndBranch(cc,i,0x500,0x72820F,0x77870F,NULL,0);
  if (i->ic_flags&ICF_SHORT_JMP && i->ic_cnt==n+2 &&
      i->ic_body[n]==0x77 && i->ic_body[n+1]==0x80) res|=2;
  FbrReset(cc,i);
  lb->addr=0x500+n+2-129;
  ICFCmpAndBranch(cc,i,0x500,0x72820F,0x77870F,NULL,0);
  if (i->ic_cnt==n+6 && i->ic_body[n]==0x0F && i->ic_body[n+1]==0x87) res|=4;
  FbrReset(cc,i);
  lb->addr=0x500+n+2+127;
  ICFCmpAndBranch(cc,i,0x500,0x72820F,0x77870F,NULL,0);
  if (i->ic_cnt==n+2 && i->ic_body[n+1]==127) res|=8;
  FbrReset(cc,i);
  lb->addr=0x500+n+2+128;
  ICFCmpAndBranch(cc,i,0x500,0x72820F,0x77870F,NULL,0);
  if (i->ic_cnt==n+6 && i->ic_body[n+2]==124) res|=16;
  FbrReset(cc,i);
  lb->flags=CMF_POP_CMP;
  lb->addr=0x500+n+2+120;
  ICFCmpAndBranch(cc,i,0x500,0x72820F,0x77870F,NULL,0);
  if (i->ic_cnt==n+6 && i->ic_body[n+2]==124) res|=32;
  return res;
}

I64 FbrRun(CCmpCtrl *cc,CIntermediateCode *i,CCodeMisc *lb,U8 *code)
{
  I64 n,k,res=0;
  lb->flags=0;
  lb->addr=64;
  for (k=0;k<8;k++) {
    FbrReset(cc,i);
    if (k&1) i->ic_flags|=ICF_ALT_TEMPLATE;
    FbrArg(&i->arg1,k>>1&1);
    FbrArg(&i->arg2,1-(k>>1&1));
    if (k&4)
      ICFCmpAndBranch(cc,i,0,0x72820F,0x77870F,code,code);
    else
      ICFCmpAndBranch(cc,i,0,0x72820F,0x77870F,NULL,0);
    n=i->ic_cnt;
    MemCpy(code,i->ic_body,n);
    code[n]=0x31;
    code[n+1]=0xC0;
    code[n+2]=0xC3;
    code[64]=0xB8;
    code[65]=1;
    MemSet(code+66,0,3);
    code[69]=0xC3;
    if (Call(code)==!(k&2)) res|=1<<k;
  }
  return res;
}

U0 BackBrProbe()
{
  CCmpCtrl *cc=CmpCtrlNew;
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode));
  CCodeMisc *fwd=CAlloc(sizeof(CCodeMisc)),*lb=CAlloc(sizeof(CCodeMisc));
  U8 *code=MAlloc(132,Fs->code_heap);
  I64 res=0,top=Fstsw>>11&7;
  U64 a,b,c,d;
  COCInit(cc);
  cc->pass=8;
  i->ic_data=fwd;
  fwd->fwd=lb;
  a=FbrSweep(cc,i,lb,FALSE,FALSE);
  b=FbrSweep(cc,i,lb,TRUE,FALSE);
  c=FbrSweep(cc,i,lb,FALSE,TRUE);
  d=FbrSweep(cc,i,lb,TRUE,TRUE);
  res=FbrLimits(cc,i,lb);
  res|=FbrRun(cc,i,lb,code)<<6;
  if (top==(Fstsw>>11&7)) res|=0x4000;
  if (cc->last_float_op_ic==i && !cc->last_dont_popable) res|=0x8000;
  COCDel(cc,&cc->coc);
  Free(code);
  Free(lb);
  Free(fwd);
  Free(i);
  CmpCtrlDel(cc);
  "Back br %X %X %X\n",res,a,b;
  "Br stack %X %X DONE\n",c,d;
}
BackBrProbe;
