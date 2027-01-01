// Kernel/StrPrint.HC throws before reading a missing argument. Check
// the same caller chain through the kernel and compiler print entries.
U8 *frame_fmt[8]={"%d","%s","%X","%*d","%.*d","%p","%n","%c"};
U8 *frame_print[12]={"StrPrintJoin","StrPrint","CatPrint","MStrPrint","Print",
                     "PrintErr","PrintWarn","StreamPrint","ExePrint","ExePrint2",
                     "StreamExePrint","KeyDescSet"};

U0 FramePrint(I64 method,U8 *fmt)
{
  U8 out[STR_LEN]="go";
  switch (method) {
    case 0: StrPrintJoin(out,fmt,0,NULL); break;
    case 1: StrPrint(out,fmt); break;
    case 2: CatPrint(out,fmt); break;
    case 3: Free(MStrPrint(fmt)); break;
    case 4: Print(fmt); break;
    case 5: PrintErr(fmt); break;
    case 6: PrintWarn(fmt); break;
    case 7: StreamPrint(fmt); break;
    case 8: ExePrint(fmt); break;
    case 9: ExePrint2(fmt); break;
    case 10: StreamExePrint(fmt); break;
    case 11: KeyDescSet(fmt); break;
  }
}

Bool FramePrintName(I64 i,U8 *name)
{
  I64 offset;
  CHash *sym=FunSegFind(Fs->except_callers[i],&offset);
  return sym && offset>0 && !StrCmp(sym->str,name);
}

I64 FrameHex()
{
  I64 i,passed=0;
  U8 prefix[STR_LEN+1],*s;
  s=StrPrint(NULL,"%X:%X:%X:%X",0,15,I64_MIN,I64_MAX);
  if (!StrCmp(s,"0:F:8000000000000000:7FFFFFFFFFFFFFFF")) passed++;
  Free(s);
  // Move a 16-digit field across the end of the initial buffer.
  MemSet(prefix,'r',STR_LEN);
  for (i=STR_LEN;i>=STR_LEN-17;i--) {
    prefix[i]=0;
    s=StrPrint(NULL,"%s%X",prefix,-1);
    if (StrLen(s)==i+16 && !MemCmp(s,prefix,i) &&
        !StrCmp(s+i,"FFFFFFFFFFFFFFFF") && MSize(s)>i+16)
      passed++;
    Free(s);
  }
  return passed;
}

U0 PrintFrames()
{
  I64 i,j,errors=0,joins=0,callers=0,untouched=0,handler;
  U8 saved[STR_LEN];
  for (i=0;i<12;i++)
    for (j=0;j<8;j++)
      try {
        if (i==11) {
          StrCpy(saved,keydev.desc);
          handler=keydev.hndlr;
        }
        FramePrint(i,frame_fmt[j]);
      } catch {
        Fs->catch_except=TRUE;
        if (Fs->except_ch=='StrPrint') errors++;
        if (FramePrintName(0,"StrPrintJoin")) joins++;
        if (i==11 && handler==keydev.hndlr && !StrCmp(saved,keydev.desc)) untouched++;
        if ((!i || FramePrintName(1,frame_print[i])) &&
            FramePrintName(1+(i!=0),"FramePrint"))
          callers++;
      }
  "Print frames %d %d %d %d %d DONE\n",errors,joins,callers,FrameHex,untouched;
}

PrintFrames;
