// Integer instructions from Terry A. Davis's Compiler/BackA.HC.
#ifaot
import U0 ICAddEct(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 op,I64 rip);
import U0 ICAddSubEctImm(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,I64 d,I64 op,I64 rip);
import U0 ICSub(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 rip);
import U0 ICAddSubEctEqu(CIntermediateCode *i,U8 pt,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 op,I64 rip);
#else
extern U0 ICAddEct(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 op,I64 rip);
extern U0 ICAddSubEctImm(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,I64 d,I64 op,I64 rip);
extern U0 ICSub(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 rip);
extern U0 ICAddSubEctEqu(CIntermediateCode *i,U8 pt,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CICType t3,I64 r3,I64 d3,I64 op,I64 rip);
#endif

U64 AddHash(CIntermediateCode *i,I64 mode)
{
  U64 h=0xCBF29CE484222325;
  I64 n,j,k,r,t,d,m,op,ty,z,b,v,x,y;
  static I64 ops[5]={0x010000000003,0x29000000052B,0x210425240423,
      0x09010D0C010B,0x310635340633};
  static I64 data[12]={0,1,-1,-129,-128,127,128,255,256,0x7FFFFFFF,
      0x80000000,0x123456789AB};
  for (m=0;m<5;m++)
    for (j=0;j<64;j++)
      for (n=0;n<16;n++) {
        i->ic_cnt=0;
        i->ic_last_start=-1;
        i->ic_flags=ICF_CODE_FINAL;
        if (j&8) i->ic_flags|=ICF_LOCK;
        if (j&16) i->ic_flags|=ICF_BY_VAL;
        op=ops[m];
        r=j&15;
        ty=RT_I8+((j>>3)&7);
        t=MDF_REG+ty;
        d=0;
        if (j&1) {
          t=MDF_DISP+ty;
          d=-16;
        }
        if (j&2) {
          t=MDF_RIP_DISP32+ty;
          d=0x2000;
        }
        if (j&4) t=MDF_REG+RT_I64;
        z=MDF_REG+RT_I64;
        b=(r+9)&15;
        if (j&32) {
          z=MDF_STK+RT_I64;
          if (mode==2) {
            z=RT_I64;
            i->ic_flags|=ICF_RES_NOT_USED;
          }
        }
        x=MDF_IMM+RT_I64;
        y=0;
        if (n<12) v=data[n];
        else {
          x=MDF_REG+RT_I64;
          y=14;
          v=0;
          if (n==13) {
            x=MDF_SIB+RT_I64;
            y=0x8903;
            v=0x300;
          } else if (n==14) {
            x=MDF_DISP+RT_U8;
            v=0x40;
          } else if (n==15) y=0;
        }
        if (mode==0) {
          if (m==1) ICSub(i,z,b,0,t,r,d,x,y,v,0x400);
          else ICAddEct(i,z,b,0,t,r,d,x,y,v,op&255,0x400);
        } else if (mode==1) {
          if (n==12) z=t;
          if (n==13) z=MDF_DISP+ty;
          if (n==14) z=MDF_RIP_DISP32+ty;
          if (n==15) b=r;
          ICAddSubEctImm(i,z,b,0,t,r,d,v,op&0xFFFF,0x400);
        } else
          ICAddSubEctEqu(i,ty,z,b,0,t,r,d,x,y,v,op,0x400);
        h=(h^i->ic_cnt)*0x100000001B3;
        for (k=0;k<i->ic_cnt;k++)
          h=(h^i->ic_body[k])*0x100000001B3;
      }
  return h;
}

I64 AddRun(CIntermediateCode *i,U8 *code)
{
  I64 n=i->ic_cnt;
  MemCpy(code,i->ic_body,n);
  code[n]=0xC3;
  i->ic_last_start=-1;
  i->ic_cnt=0;
  return Call(code);
}

U0 BackAddProbe()
{
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode));
  U8 *code=MAlloc(132,Fs->code_heap);
  I64 r=MDF_REG+RT_I64,x=MDF_IMM+RT_I64,res=0,v=0x1234;
  U64 a,b,c;
  i->ic_last_start=-1;
  ICAddEct(i,r,0,0,x,0,123,x,0,45,3,0);
  if (AddRun(i,code)==168) res|=1;
  ICSub(i,r,0,0,x,0,123,x,0,45,0);
  if (AddRun(i,code)==78) res|=2;
  ICAddSubEctImm(i,r,0,0,x,0,20,1,3,0);
  if (AddRun(i,code)==21) res|=4;
  ICAddSubEctImm(i,r,0,0,x,0,20,0x100000002,0x52B,0);
  if (AddRun(i,code)==-0xFFFFFFEE) res|=8;
  ICAddSubEctEqu(i,RT_I64,r,0,0,x,0,&v,x,0,42,0x010000000003,0);
  if (AddRun(i,code)==0x125E && v==0x125E) res|=16;
  ICAddSubEctEqu(i,RT_I64,r,0,0,x,0,&v,x,0,0xFF,0x210425240423,0);
  if (AddRun(i,code)==0x5E && v==0x5E) res|=32;
  ICAddSubEctEqu(i,RT_U16,r,0,0,x,0,&v,x,0,0x100,0x09010D0C010B,0);
  if (AddRun(i,code)==0x15E && v==0x15E) res|=64;
  ICAddSubEctEqu(i,RT_U8,r,0,0,x,0,&v,x,0,0xFF,0x310635340633,0);
  if (AddRun(i,code)==0xA1 && v==0x1A1) res|=128;
  a=AddHash(i,0);
  b=AddHash(i,1);
  c=AddHash(i,2);
  Free(code);
  Free(i);
  "Back add %X %X %X %X DONE\n",res,a,b,c;
}
BackAddProbe;
