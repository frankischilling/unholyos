// Machine instructions from Terry A. Davis's Compiler/BackLib.HC.
#ifaot
import U0 ICU8(CIntermediateCode *i,U8 b);
import U0 ICRex(CIntermediateCode *i,U8 b);
import U0 ICOpSizeRex(CIntermediateCode *i,U8 b);
import U0 ICU16(CIntermediateCode *i,U16 w);
import U0 ICU24(CIntermediateCode *i,U32 d);
import U0 ICU32(CIntermediateCode *i,U32 d);
import U0 ICU64(CIntermediateCode *i,U64 q);
import U0 ICAddRSP(CIntermediateCode *i,I64 n,Bool opt=TRUE);
import I64 ICModr1(I64 r,CICType t,I64 r2,I64 d);
import U0 ICModr2(CIntermediateCode *i,I64 m,CICType t,I64 d,I64 rip=0);
import U0 ICSlashOp(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 op,I64 rip);
import U0 ICPush(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 rip);
import U0 ICPushRegs(CIntermediateCode *i,I64 mask);
import U0 ICPop(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 rip);
import U0 ICPopRegs(CIntermediateCode *i,I64 mask);
import U0 ICZero(CIntermediateCode *i,I64 r);
import U0 ICTest(CIntermediateCode *i,I64 r);
import I64 ICBuiltInFloatConst(F64 d);
#else
extern U0 ICU8(CIntermediateCode *i,U8 b);
extern U0 ICRex(CIntermediateCode *i,U8 b);
extern U0 ICOpSizeRex(CIntermediateCode *i,U8 b);
extern U0 ICU16(CIntermediateCode *i,U16 w);
extern U0 ICU24(CIntermediateCode *i,U32 d);
extern U0 ICU32(CIntermediateCode *i,U32 d);
extern U0 ICU64(CIntermediateCode *i,U64 q);
extern U0 ICAddRSP(CIntermediateCode *i,I64 n,Bool opt=TRUE);
extern I64 ICModr1(I64 r,CICType t,I64 r2,I64 d);
extern U0 ICModr2(CIntermediateCode *i,I64 m,CICType t,I64 d,I64 rip=0);
extern U0 ICSlashOp(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 op,I64 rip);
extern U0 ICPush(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 rip);
extern U0 ICPushRegs(CIntermediateCode *i,I64 mask);
extern U0 ICPop(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 rip);
extern U0 ICPopRegs(CIntermediateCode *i,I64 mask);
extern U0 ICZero(CIntermediateCode *i,I64 r);
extern U0 ICTest(CIntermediateCode *i,I64 r);
extern I64 ICBuiltInFloatConst(F64 d);
#endif

Bool BackBytes(CIntermediateCode *i,I64 len,I64 value)
{
  Bool ok=i->ic_cnt==len && !MemCmp(i->ic_body,&value,len);
  i->ic_cnt=0;
  i->ic_last_start=-1;
  return ok;
}

U64 BackModrHash()
{
  I64 t,r,b,k,j,m;
  static I64 disp[5]={-129,-128,0,127,128};
  U64 h=0xCBF29CE484222325;
  for (t=RT_I8;t<=RT_U64;t++)
    for (r=0;r<16;r++)
      for (b=0;b<16;b++) {
        h=(h^ICModr1(r,MDF_REG+t,b,0))*0x100000001B3;
        for (j=0;j<5;j++) {
          h=(h^ICModr1(r,MDF_DISP+t,b,disp[j]))*0x100000001B3;
          for (k=0;k<4;k++) {
            m=b+((15-r)<<8)+(k<<14);
            h=(h^ICModr1(r,MDF_SIB+t,m,disp[j]))*0x100000001B3;
          }
        }
      }
  return h;
}

U0 BackLibProbe()
{
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode)),prev;
  I64 res=0,m,r=MDF_REG+RT_I64,d=MDF_DISP+RT_I64,s=MDF_SIB+RT_I64;
  I64 p=MDF_RIP_DISP32+RT_I32,x=MDF_IMM+RT_I64;
  U8 *b=i->ic_body;
  Bool silent;
  i->ic_last_start=-1;
  ICU8(i,0x12);
  ICRex(i,0);
  ICRex(i,0x4D);
  ICOpSizeRex(i,0);
  ICOpSizeRex(i,0x41);
  if (BackBytes(i,5,0x4166664D12)) res|=1;
  ICU16(i,0x2211);
  ICU24(i,0x66554433);
  if (b[5]==0x66 && BackBytes(i,5,0x5544332211)) res|=2;
  ICU32(i,0x44332211);
  if (BackBytes(i,4,0x44332211)) res|=4;
  ICU64(i,0xFEDCBA9876543210);
  if (BackBytes(i,8,0xFEDCBA9876543210)) res|=8;
  ICAddRSP(i,64);
  ICAddRSP(i,63);
  if (!i->ic_last_start && BackBytes(i,4,0x7FC48348)) res|=16;
  ICAddRSP(i,-128);
  if (BackBytes(i,7,0x80EC8148)) res|=32;
  ICAddRSP(i,3000);
  ICAddRSP(i,-3000);
  if (!i->ic_cnt && !i->ic_last_start) res|=64;
  i->ic_last_start=-1;
  ICAddRSP(i,8,FALSE);
  if (i->ic_last_start==-1 && BackBytes(i,4,0x08C48348)) res|=128;
  MemSet(&prev,0,sizeof(prev));
  prev.ic_last_start=-1;
  ICAddRSP(&prev,-48);
  i->ic_code=IC_ADD;
  i->last=&prev;
  i->ic_flags=ICF_CODE_FINAL;
  ICAddRSP(i,64);
  if (prev.ic_flags&ICF_DEL_PREV_INS && i->ic_flags==ICF_PREV_DELETED &&
      BackBytes(i,4,0x10C48348)) res|=256;
  ICAddRSP(i,64);
  if (BackBytes(i,4,0x40C48348)) res|=512;
  i->ic_code=i->ic_flags=0;
  silent=Silent(TRUE);
  try {
    ICAddRSP(i,0x80000000);
  } catch {
    if (Fs->except_ch=='Compiler' && !i->ic_cnt) res|=1024;
    Fs->catch_except=TRUE;
  }
  Silent(silent);
  if (ICModr1(0,r,3,0)==0xC34800 && ICModr1(9,r,15,0)==0xCF4D00) res|=2048;
  if (ICModr1(1,MDF_REG+RT_U8,2,0)==0xCA0000 &&
      ICModr1(1,MDF_REG+RT_U8,4,0)==0xCC4000) res|=4096;
  if (ICModr1(2,d,0,0)==0x104801 && ICModr1(2,d,13,0)==0x554902) res|=8192;
  if (ICModr1(0,d,1,-128)==0x414802 && ICModr1(0,d,1,-129)==0x814803) res|=16384;
  if (ICModr1(8,s,0x8903,0)==0x8B044E04) res|=32768;
  if (ICModr1(1,s,0x810D,0)==0x8D4C4905) res|=0x10000;
  m=ICModr1(2,s,0x4220,16);
  if (m==0x55144806) res|=0x20000;
  ICModr2(i,m,s,0x44332211);
  if (BackBytes(i,5,0x4433221155)) res|=0x40000;
  ICModr2(i,0x8A000005,s,-128);
  if (BackBytes(i,2,0x808A)) res|=0x80000;
  i->ic_flags=ICF_CODE_FINAL;
  m=ICModr1(2,p,0,0);
  ICU8(i,0x90);
  ICModr2(i,m,p,0x1080,0x1000);
  if (m==0x150007 && !i->ic_flags && BackBytes(i,5,0x7B90)) res|=0x100000;
  ICModr2(i,8,RT_U16,0x1080,0x1000);
  if (BackBytes(i,4,0x7A)) res|=0x200000;
  i->ic_flags=ICF_LOCK;
  ICSlashOp(i,MDF_DISP+RT_I16,5,-4,0xFFFE00,0);
  if (BackBytes(i,5,0xFC45FF66F0)) res|=0x400000;
  ICSlashOp(i,p,0,0x100,0xC7C600,0);
  if (BackBytes(i,6,0xF605C7)) res|=0x800000;
  ICSlashOp(i,MDF_REG+RT_I8,10,0,0xF7F603,0);
  if (BackBytes(i,3,0xDAF749)) res|=0x1000000;
  i->ic_flags=0;
  ICPushRegs(i,0x8109);
  if (BackBytes(i,6,0x574950495350)) res|=0x2000000;
  ICPopRegs(i,0x8109);
  if (BackBytes(i,6,0x585B58495F49)) res|=0x4000000;
  ICPush(i,x,0,-128,0);
  if (BackBytes(i,2,0x806A)) res|=0x8000000;
  ICPush(i,x,0,128,0);
  if (BackBytes(i,5,0x8068)) res|=0x10000000;
  ICPush(i,d,5,-8,0);
  if (BackBytes(i,4,0xF875FF48)) res|=0x20000000;
  ICPop(i,d,9,8,0);
  if (BackBytes(i,4,0x08418F49)) res|=0x40000000;
  ICPush(i,r,11,0,0);
  ICPop(i,r,11,0,0);
  if (BackBytes(i,4,0x5B495349)) res|=0x80000000;
  ICZero(i,1);
  ICZero(i,10);
  if (BackBytes(i,5,0xD2334DC933)) res|=0x100000000;
  ICTest(i,0);
  ICTest(i,10);
  if (BackBytes(i,6,0xD2854DC08548)) res|=0x200000000;
  if (ICBuiltInFloatConst(0.0)==0xEED9 && ICBuiltInFloatConst(1.0)==0xE8D9)
    res|=0x400000000;
  if (!ICBuiltInFloatConst(2.0) && !ICBuiltInFloatConst(3.141592653589793) &&
      ICBuiltInFloatConst(0x400921FB54442D18(F64))==0xEBD9)
    res|=0x800000000;
  Free(i);
  "Back lib %X %X DONE\n",res,BackModrHash;
}
BackLibProbe;
