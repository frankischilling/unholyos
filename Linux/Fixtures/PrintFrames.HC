// Kernel/StrPrint.HC throws before reading a missing argument. Check
// the same caller chain through the kernel and compiler print entries.
U8 *frame_fmt[8]={"%d","%s","%X","%*d","%.*d","%p","%n","%c"};
U8 *frame_print[11]={"StrPrintJoin","StrPrint","CatPrint","MStrPrint","Print",
                     "PrintErr","PrintWarn","StreamPrint","ExePrint","ExePrint2",
                     "StreamExePrint"};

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
  }
}

Bool FramePrintName(I64 i,U8 *name)
{
  I64 offset;
  CHash *sym=FunSegFind(Fs->except_callers[i],&offset);
  return sym && offset>0 && !StrCmp(sym->str,name);
}

U0 PrintFrames()
{
  I64 i,j,errors=0,joins=0,callers=0;
  for (i=0;i<11;i++)
    for (j=0;j<8;j++)
      try {
        FramePrint(i,frame_fmt[j]);
      } catch {
        Fs->catch_except=TRUE;
        if (Fs->except_ch=='StrPrint') errors++;
        if (FramePrintName(0,"StrPrintJoin")) joins++;
        if ((!i || FramePrintName(1,frame_print[i])) &&
            FramePrintName(1+(i!=0),"FramePrint"))
          callers++;
      }
  "Print frames %d %d %d DONE\n",errors,joins,callers;
}

PrintFrames;
