// Linked integer emission from Terry A. Davis's Compiler/BackC.HC.
#ifaot
import U0 ICSwitch(CIntermediateCode *i,I64 rip,Bool nobound,CCmpCtrl *cc,U8 *buf,I64 rip2);
#else
extern U0 ICSwitch(CIntermediateCode *i,I64 rip,Bool nobound,CCmpCtrl *cc,U8 *buf,I64 rip2);
#endif

U0 BcReset(CIntermediateCode *i)
{
  i->ic_last_start=-1;
  i->ic_cnt=0;
  i->ic_flags=ICF_CODE_FINAL;
}

U0 BcArg(CICArg *a,I64 j)
{
  static I64 vals[10]={0,1,-129,127,128,0x100000002,31,32,63,64};
  a->reg=0;
  a->disp=0;
  a->type=MDF_IMM+RT_I64;
  if (j<10) a->disp=vals[j];
  else if (j<13) {
    a->type=MDF_REG+RT_I64;
    if (j==11) a->reg=6;
    if (j==12) a->reg=12;
  } else if (j<16) {
    a->type=MDF_DISP+RT_I64;
    a->reg=13;
    if (j==14) a->disp=-8;
    if (j==15) a->disp=999;
  } else if (j==16) {
    a->type=MDF_SIB+RT_U8;
    a->reg=0x2105;
    a->disp=12;
  } else if (j==17) {
    a->type=MDF_RIP_DISP32+RT_U8;
    a->disp=0x1553;
  } else if (j==18) a->type=MDF_STK+RT_I64;
  else {
    a->type=MDF_DISP+RT_I16;
    a->reg=5;
    a->disp=-8;
  }
}

U64 BcHash(CIntermediateCode *i,U64 h)
{
  I64 k;
  h=(h^i->ic_cnt)*0x100000001B3;
  for (k=0;k<i->ic_cnt;k++)
    h=(h^i->ic_body[k])*0x100000001B3;
  return h;
}


U64 BcSweep(CCmpCtrl *cc,CIntermediateCode *i,CCodeMisc *lb,Bool final)
{
  U64 h=0xCBF29CE484222325;
  I64 n,j;
  U8 *buf=NULL;
  static I64 lo[8]={-128,0,-129,0,-65536,0,0,-32768};
  static I64 hi[8]={127,255,256,65535,65536,65536,0,32767};
  if (final) buf=0x2000;
  for (n=0;n<32;n++)
    for (j=0;j<400;j++) {
      BcReset(i);
      BcArg(&i->arg1,j%20);
      BcArg(&i->arg2,j/20);
      if (n&8) i->ic_flags|=ICF_SHORT_JMP;
      lb->flags=0;
      lb->dft->addr=0x3000+j-200;
      lb->jmp_table[0]->addr=0x5000+lo[n&7];
      lb->jmp_table[1]->addr=0x5000+hi[n&7];
      if ((n&7)==6) lb->jmp_table[1]->addr=INVALID_PTR;
      if (final && (n&7)<4) lb->flags=4<<(n&7);
      ICSwitch(i,0x3000,n>>4,cc,buf,0x700);
      h=BcHash(i,h^lb->flags^i->ic_flags);
    }
  return h;
}

U0 BackCaseProbe()
{
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode));
  CCodeMisc *lb=CAlloc(sizeof(CCodeMisc)),*pool=CAlloc(4*sizeof(CCodeMisc));
  CCodeMisc *targets[2];
  CCmpCtrl *cc=CmpCtrlNew;
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CAOTAbsAddr *a;
  U64 x,y;
  I64 res=0;
  i->ic_data=lb;
  lb->begin=pool;
  lb->dft=pool+1;
  lb->range=2;
  lb->addr=0x4080;
  lb->begin->addr=0x5000;
  targets[0]=pool+2;
  targets[1]=pool+3;
  lb->jmp_table=targets;
  x=BcSweep(cc,i,lb,FALSE);
  y=BcSweep(cc,i,lb,TRUE);
  lb->flags=0;
  BcArg(&i->arg1,11);
  BcArg(&i->arg2,1);
  BcReset(i);
  targets[0]->addr=0x4F80;
  targets[1]->addr=0x507F;
  ICSwitch(i,0,TRUE,cc,NULL,0);
  if (lb->flags==CMF_I8_JMP_TABLE && i->ic_cnt==17) res|=1;
  if (!(i->ic_flags&ICF_CODE_FINAL) && i->ic_body[16]==0x90) res|=2;
  BcReset(i);
  lb->flags=0;
  targets[0]->addr=0x5000;
  targets[1]->addr=0x50FF;
  ICSwitch(i,0,TRUE,cc,NULL,0);
  if (lb->flags==CMF_U8_JMP_TABLE && i->ic_body[15]==0x90) res|=4;
  BcReset(i);
  lb->flags=0;
  targets[0]->addr=0x4F7F;
  ICSwitch(i,0,TRUE,cc,NULL,0);
  if (lb->flags==CMF_I16_JMP_TABLE && i->ic_body[16]==0xE3) res|=8;
  BcReset(i);
  lb->flags=0;
  targets[0]->addr=0x14FFF;
  ICSwitch(i,0,TRUE,cc,NULL,0);
  if (lb->flags==CMF_U16_JMP_TABLE && i->ic_cnt==17) res|=16;
  BcReset(i);
  lb->flags=0;
  targets[1]->addr=INVALID_PTR;
  ICSwitch(i,0,TRUE,cc,NULL,0);
  if (!lb->flags && i->ic_body[0]==0x8B && i->ic_cnt==17) res|=32;
  BcReset(i);
  lb->dft->addr=45;
  ICSwitch(i,0,FALSE,cc,NULL,0);
  if (i->ic_flags&ICF_SHORT_JMP && i->ic_body[4]==0x73 && i->ic_body[5]==39) res|=64;
  BcReset(i);
  lb->dft->addr=INVALID_PTR;
  ICSwitch(i,0,FALSE,cc,NULL,0);
  if (!(i->ic_flags&ICF_SHORT_JMP) && i->ic_cnt==27) res|=128;
  BcReset(i);
  cc->flags|=CCF_AOT_COMPILE;
  cc->aotc=ctrl;
  ctrl->rip=0x7000;
  ICSwitch(i,0,TRUE,cc,1,0x100);
  a=ctrl->abss;
  if (a && !a->next && a->type==AAT_ADD_U32 && a->rip==0x103) res|=256;
  if (i->ic_body[3]==0x80 && i->ic_body[4]==0xB0) res|=512;
  BcReset(i);
  lb->flags=CMF_U8_JMP_TABLE;
  ICSwitch(i,0,TRUE,cc,1,0x200);
  a=ctrl->abss;
  if (a && a->rip==0x209 && a->next->rip==0x203 && a->next->next->rip==0x103) res|=1024;
  if (i->ic_body[9]==0 && i->ic_body[10]==0xC0) res|=2048;
  LinkedLstDel(ctrl->abss);
  cc->aotc=NULL;
  cc->flags&=~CCF_AOT_COMPILE;
  CmpCtrlDel(cc);
  Free(ctrl);
  Free(pool);
  Free(lb);
  Free(i);
  "Back case %X %X %X DONE\n",res,x,y;
}
BackCaseProbe;
