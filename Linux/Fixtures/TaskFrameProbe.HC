// Variadic argument order and cleanup from Terry A. Davis's Kernel/StrPrint.HC,
// Kernel/StrScan.HC and Kernel/KeyDev.HC.
U0 TaskFrameProbe()
{
  I64 i,a=0,b=0,c=0,bits=0;
  U8 buf[160],*p,*stk=GetRSP,*old_desc=StrNew(keydev.desc);
  U8 *old_hndlr=keydev.hndlr;
  p=MStrPrint("plain");
  if (!StrCmp(p,"plain") && GetRSP==stk)
    bits|=1;
  Free(p);
  p=MStrPrint("%d/%s/%X/%d/%d/%d/%d/%d",1,"abc",0x1234,-4,5,6,7,8);
  if (!StrCmp(p,"1/abc/1234/-4/5/6/7/8") && GetRSP==stk)
    bits|=2;
  Free(p);
  if (StrPrint(buf,"%d %d %d",17,-23,45)==buf && GetRSP==stk)
    bits|=4;
  StrScan(buf,"%d %d %d",&a,&b,&c);
  if (a==17 && b==-23 && c==45 && GetRSP==stk)
    bits|=8;
  if (CatPrint(buf," %s %d","done",42)==buf &&
      !StrCmp(buf,"17 -23 45 done 42") && GetRSP==stk)
    bits|=16;
  KeyDescSet("Cmd /%s%d","Frame",23);
  if (!StrCmp(keydev.desc,"Cmd /Frame23") && keydev.hndlr && GetRSP==stk)
    bits|=32;
  StrCpy(keydev.desc,old_desc);
  keydev.hndlr=old_hndlr;
  Free(old_desc);
  for (i=0;i<32;i++) {
    StrPrint(buf,"%d",i);
    CatPrint(buf,"/%d/%d",i+1,i+2);
    if (GetRSP!=stk)
      break;
  }
  if (i==32 && !StrCmp(buf,"31/32/33"))
    bits|=64;
  "Task frames %X DONE\n",bits;
}
TaskFrameProbe;
