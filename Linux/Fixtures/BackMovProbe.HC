// Machine instructions from Terry A. Davis's Compiler/BackLib.HC.
#ifaot
import U0 ICMov(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,I64 rip);
import U0 ICLea(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CCmpCtrl *cc,U8 *buf,I64 rip);
import U0 ICDeref(CIntermediateCode *i,I64 rip);
import U0 ICU8(CIntermediateCode *i,U8 b);
import U0 ICPush(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 rip);
import U0 ICPop(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 rip);
#else
extern U0 ICMov(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,I64 rip);
extern U0 ICLea(CIntermediateCode *i,CICType t1,I64 r1,I64 d1,CICType t2,I64 r2,I64 d2,CCmpCtrl *cc,U8 *buf,I64 rip);
extern U0 ICDeref(CIntermediateCode *i,I64 rip);
extern U0 ICU8(CIntermediateCode *i,U8 b);
extern U0 ICPush(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 rip);
extern U0 ICPop(CIntermediateCode *i,CICType t,I64 r,I64 d,I64 rip);
#endif

Bool MovBytes(CIntermediateCode *i,I64 n,I64 bits)
{
  Bool ok=i->ic_cnt==n && !MemCmp(i->ic_body,&bits,n);
  i->ic_cnt=0;
  i->ic_last_start=-1;
  return ok;
}

U64 BackMovHash(CIntermediateCode *i)
{
  I64 t,r,b,j,k,v,mode=MDF_REG+RT_I64;
  static I64 values[15]={-0x80000001,-0x80000000,-129,-128,-1,0,1,127,
                  128,255,256,0x7FFFFFFF,0x80000000,0xFFFFFFFF,0x100000000};
  U64 h=0xCBF29CE484222325;
  i->ic_code=0;
  for (r=0;r<16;r++)
    for (j=0;j<271;j++) {
      i->ic_cnt=0;
      i->ic_last_start=-1;
      if (j<15)
        ICMov(i,mode,r,0,MDF_IMM+RT_I64,0,values[j],0);
      else {
        v=j-15;
        t=MDF_DISP+RT_I8+((v>>4)&7);
        b=v&15;
        if (v&128)
          ICMov(i,t,b,-8,mode,r,0,0);
        else
          ICMov(i,mode,r,0,t,b,-8,0);
      }
      h=(h^i->ic_cnt)*0x100000001B3;
      for (k=0;k<i->ic_cnt;k++)
        h=(h^i->ic_body[k])*0x100000001B3;
    }
  return h;
}

U0 BackMovProbe()
{
  CCmpCtrl *cc=CmpCtrlNew("",CCF_DONT_FREE_BUF|CCF_AOT_COMPILE);
  CAOTCtrl *ctrl=CAlloc(sizeof(CAOTCtrl));
  CIntermediateCode *i=CAlloc(sizeof(CIntermediateCode)),prev;
  I64 res=0,r=MDF_REG+RT_I64,x=MDF_IMM+RT_I64,d=MDF_DISP+RT_I64;
  I64 p=MDF_RIP_DISP32+RT_I64,s=MDF_STK+RT_I64,val=0x123456789ABCDEF0;
  U8 *b=i->ic_body,*code=MAlloc(32,Fs->code_heap);
  cc->aotc=ctrl;
  i->ic_last_start=-1;
  ICMov(i,r,0,0,x,0,0,0);
  if (!i->ic_last_start && MovBytes(i,2,0xC033)) res|=1;
  ICMov(i,r,2,0,x,0,42,0);
  if (MovBytes(i,4,0x2AB2D233)) res|=2;
  ICMov(i,r,6,0,x,0,200,0);
  if (MovBytes(i,5,0xC8B640F633)) res|=4;
  ICMov(i,r,10,0,x,0,255,0);
  if (MovBytes(i,6,0xFFB241D2334D)) res|=8;
  ICMov(i,r,1,0,x,0,-128,0);
  if (MovBytes(i,6,0xC9BE0F4880B1)) res|=16;
  ICMov(i,r,13,0,x,0,-1,0);
  if (MovBytes(i,7,0xEDBE0F4DFFB541)) res|=32;
  ICMov(i,r,15,0,x,0,0xFFFFFFFF,0);
  if (MovBytes(i,6,0xFFFFFFFFBF41)) res|=64;
  ICMov(i,r,1,0,x,0,-129,0);
  if (MovBytes(i,8,0xC96348FFFFFF7FB9)) res|=128;
  ICMov(i,r,0,0,x,0,val,0);
  if (i->ic_cnt==10 && b[0]==0x48 && b[1]==0xB8 && !MemCmp(b+2,&val,8)) res|=256;
  ICU8(i,0xC3);
  MemCpy(code,b,i->ic_cnt);
  if (Call(code)==val) res|=512;
  i->ic_cnt=0;
  i->ic_last_start=-1;
  ICMov(i,r,0,0,r,0,0,0);
  if (!i->ic_cnt && i->ic_last_start==-1) res|=1024;
  ICMov(i,r,8,0,r,2,0,0);
  ICMov(i,r,2,0,r,8,0,0);
  if (MovBytes(i,3,0xC28B4C)) res|=2048;
  ICMov(i,r,2,0,d,5,-8,0);
  ICMov(i,d,5,-8,r,2,0,0);
  if (MovBytes(i,4,0xF8558B48)) res|=4096;
  ICMov(i,r,0,0,MDF_DISP+RT_I8,1,0,0);
  if (MovBytes(i,4,0x01BE0F48)) res|=8192;
  ICMov(i,r,0,0,MDF_DISP+RT_U16,1,0,0);
  if (MovBytes(i,4,0x01B70F48)) res|=16384;
  ICMov(i,r,9,0,MDF_DISP+RT_I32,10,7,0);
  if (MovBytes(i,4,0x074A634D)) res|=32768;
  ICMov(i,r,1,0,MDF_DISP+RT_U32,0,0,0);
  if (MovBytes(i,2,0x088B)) res|=0x10000;
  i->ic_flags=ICF_LOCK;
  ICMov(i,MDF_DISP+RT_I16,5,0,x,0,0x6655,0);
  if (i->ic_flags==ICF_LOCK && MovBytes(i,6,0x66550045C766)) res|=0x20000;
  i->ic_flags=ICF_CODE_FINAL;
  ICMov(i,r,0,0,p,0,0x1080,0x1000);
  if (!i->ic_flags && MovBytes(i,7,0x79058B48)) res|=0x40000;
  ICMov(i,d,1,0,d,2,0,0);
  if (MovBytes(i,6,0x1989481A8B48)) res|=0x80000;
  i->ic_flags=ICF_PUSH_CMP;
  ICMov(i,s,0,0,r,0,0,0);
  if (MovBytes(i,3,0x53505B)) res|=0x100000;
  i->ic_flags=0;
  ICMov(i,r,2,0,s,0,0,0);
  if (MovBytes(i,1,0x5A)) res|=0x200000;
  ICPush(i,MDF_DISP+RT_U8,1,0,0);
  if (MovBytes(i,6,0x534819B60F48)) res|=0x400000;
  ICPop(i,MDF_DISP+RT_I8,1,0,0);
  if (MovBytes(i,3,0x19885B)) res|=0x800000;
  ICLea(i,r,9,0,d,13,16,cc,NULL,0);
  if (MovBytes(i,4,0x104D8D4D)) res|=0x1000000;
  i->ic_flags=ICF_CODE_FINAL;
  ICLea(i,s,0,0,p,0,0x12345678,cc,b,0x200);
  if (!i->ic_flags && MovBytes(i,5,0x1234567868)) res|=0x2000000;
  if (ctrl->abss && ctrl->abss->rip==0x201 && ctrl->abss->type==AAT_ADD_U32)
    res|=0x4000000;
  cc->flags|=CCF_NO_ABSS;
  ICLea(i,s,0,0,p,0,0x1234,cc,b,0x300);
  if (ctrl->abss && !ctrl->abss->next && MovBytes(i,5,0x123468)) res|=0x8000000;
  i->arg1.type=r;
  i->arg1.reg=5;
  i->arg1.disp=-16;
  i->arg1_type_pointed_to=RT_U8;
  i->res.type=r;
  i->res.reg=0;
  ICDeref(i,0);
  if (MovBytes(i,5,0xF045B60F48)) res|=0x10000000;
  i->arg1.type=d;
  i->arg1.reg=2;
  i->arg1.disp=0;
  i->arg1_type_pointed_to=RT_I64;
  ICDeref(i,0);
  if (MovBytes(i,6,0x018B480A8B48)) res|=0x20000000;
  MemSet(&prev,0,sizeof(prev));
  prev.ic_last_start=-1;
  ICMov(&prev,r,2,0,r,9,0,0);
  i->last=&prev;
  i->ic_code=IC_ADD;
  i->ic_flags=ICF_CODE_FINAL;
  ICMov(i,r,9,0,r,2,0,0);
  if (!i->ic_cnt && !i->ic_flags) res|=0x40000000;
  ICMov(i,r,9,0,r,1,0,0);
  if (MovBytes(i,3,0xC98B4C)) res|=0x80000000;
  LinkedLstDel(ctrl->abss);
  cc->aotc=NULL;
  CmpCtrlDel(cc);
  Free(ctrl);
  Free(code);
  "Back mov %X %X DONE\n",res,BackMovHash(i);
  Free(i);
}
BackMovProbe;
