// Linked integer emission from Terry A. Davis's Compiler/BackC.HC.
#ifaot
import U0 ICQueInit(CIntermediateCode *i,I64 rip);
import U0 ICQueIns(CIntermediateCode *i,I64 rip);
import U0 ICQueInsRev(CIntermediateCode *i,I64 rip);
import U0 ICQueRem(CIntermediateCode *i,I64 rip);
import U0 ICMinMax(CIntermediateCode *i,I64 op,I64 rip);
import U0 ICSqr(CIntermediateCode *i,I64 op,I64 rip);
import U0 ICModU64(CIntermediateCode *i,I64 rip);
import U0 ICSwap(CIntermediateCode *i,I64 rip);
import U0 ICLocalVarInit(CIntermediateCode *i);
#else
extern U0 ICQueInit(CIntermediateCode *i,I64 rip);
extern U0 ICQueIns(CIntermediateCode *i,I64 rip);
extern U0 ICQueInsRev(CIntermediateCode *i,I64 rip);
extern U0 ICQueRem(CIntermediateCode *i,I64 rip);
extern U0 ICMinMax(CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICSqr(CIntermediateCode *i,I64 op,I64 rip);
extern U0 ICModU64(CIntermediateCode *i,I64 rip);
extern U0 ICSwap(CIntermediateCode *i,I64 rip);
extern U0 ICLocalVarInit(CIntermediateCode *i);
#endif

U0 BqReset(CIntermediateCode *i)
{
  i->ic_last_start=-1;
  i->ic_cnt=0;
  i->ic_flags=ICF_CODE_FINAL;
}

U0 BqArg(CICArg *a,I64 j)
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

U64 BqHash(CIntermediateCode *i,U64 h)
{
  I64 k;
  h=(h^i->ic_cnt)*0x100000001B3;
  for (k=0;k<i->ic_cnt;k++)
    h=(h^i->ic_body[k])*0x100000001B3;
  return h;
}

I64 BqRun(CIntermediateCode *i,U8 *code)
{
  MemCpy(code,i->ic_body,i->ic_cnt);
  code[i->ic_cnt]=0xC3;
  BqReset(i);
  return Call(code);
}

U64 BqSweep(CIntermediateCode *i,Bool que)
{
  U64 h=0xCBF29CE484222325;
  I64 n,j;
  for (n=0;n<8;n++)
    for (j=0;j<400;j++) {
      BqReset(i);
      BqArg(&i->arg1,j%20);
      BqArg(&i->arg2,j/20);
      if (que) {
        if (n==0) ICQueInit(i,0x700);
        else if (n==1) ICQueIns(i,0x700);
        else if (n==2) ICQueInsRev(i,0x700);
        else if (n==3) ICQueRem(i,0x700);
        else {
          i->ic_code=IC_SWAP_U8+n-4;
          ICSwap(i,0x700);
        }
      } else if (n==0) ICMinMax(i,0x4F,0x700);
      else if (n==1) ICMinMax(i,0x4C,0x700);
      else if (n==2) ICMinMax(i,0x47,0x700);
      else if (n==3) ICMinMax(i,0x42,0x700);
      else if (n==4) ICSqr(i,0xF7F605,0x700);
      else if (n==5) ICSqr(i,0xF7F604,0x700);
      else if (n==6) ICModU64(i,0x700);
      else {
        i->ic_data=j;
        ICLocalVarInit(i);
      }
      h=BqHash(i,h);
    }
  return h;
}

U0 BackQueProbe()
{
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode));
  CQue *head=CAlloc(sizeof(CQue)),*a=CAlloc(sizeof(CQue)),*b=CAlloc(sizeof(CQue));
  U8 *code=MAlloc(132,Fs->code_heap);
  I64 res=0,v=47,w=14;
  U64 x,y;
  U8 old=sys_var_init_val;
  i->last=i;
  sys_var_init_val=0x5A;
  x=BqSweep(i,TRUE);
  y=BqSweep(i,FALSE);
  BqReset(i);
  i->ic_data=77;
  ICLocalVarInit(i);
  if (i->ic_cnt==22 && i->ic_body[11]==77 && i->ic_body[16]==0x5A) res|=1;
  sys_var_init_val=old;
  BqReset(i);
  BqArg(&i->arg1,0);
  BqArg(&i->arg2,0);
  i->arg1.disp=head;
  ICQueInit(i,0);
  BqRun(i,code);
  if (head->next==head && head->last==head) res|=2;
  i->arg2.disp=a;
  ICQueIns(i,0);
  BqRun(i,code);
  if (head->next==a && head->last==a && a->next==head && a->last==head) res|=4;
  i->arg2.disp=b;
  ICQueInsRev(i,0);
  BqRun(i,code);
  if (a->next==b && b->last==a && b->next==head && head->last==b) res|=8;
  i->arg1.disp=a;
  ICQueRem(i,0);
  BqRun(i,code);
  if (head->next==b && b->last==head) res|=16;
  i->arg1.disp=b;
  ICQueRem(i,0);
  BqRun(i,code);
  if (head->next==head && head->last==head) res|=32;
  i->arg1.disp=5;
  i->arg2.disp=&v;
  ICModU64(i,0);
  if (BqRun(i,code)==2 && v==9) res|=64;
  i->arg1.disp=-5;
  i->arg2.disp=7;
  ICMinMax(i,0x4F,0);
  if (BqRun(i,code)==-5) res|=128;
  ICMinMax(i,0x4C,0);
  if (BqRun(i,code)==7) res|=256;
  ICMinMax(i,0x47,0);
  if (BqRun(i,code)==7) res|=512;
  ICMinMax(i,0x42,0);
  if (BqRun(i,code)==-5) res|=1024;
  ICSqr(i,0xF7F605,0);
  if (BqRun(i,code)==25) res|=2048;
  i->arg1.disp=&v;
  i->arg2.disp=&w;
  v=0xA1B2C3D4E5F68798;
  w=0x1122334455667788;
  i->ic_code=IC_SWAP_U8;
  ICSwap(i,0);
  BqRun(i,code);
  if (v==0xA1B2C3D4E5F68788 && w==0x1122334455667798) res|=4096;
  i->ic_code=IC_SWAP_U16;
  ICSwap(i,0);
  BqRun(i,code);
  if (v==0xA1B2C3D4E5F67798 && w==0x1122334455668788) res|=8192;
  i->ic_code=IC_SWAP_U32;
  ICSwap(i,0);
  BqRun(i,code);
  if (v==0xA1B2C3D455668788 && w==0x11223344E5F67798) res|=16384;
  i->ic_code=IC_SWAP_I64;
  ICSwap(i,0);
  BqRun(i,code);
  if (w==0xA1B2C3D455668788 && v==0x11223344E5F67798) res|=32768;
  Free(head);
  Free(a);
  Free(b);
  Free(code);
  Free(i);
  "Back que %X %X %X DONE\n",res,x,y;
}
BackQueProbe;
