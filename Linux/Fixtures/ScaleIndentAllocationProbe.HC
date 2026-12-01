U0 ScaleIndentAllocationProbe()
{
  U8 *p=ScaleIndent("\tunchanged suffix",-32.0);
  I64 result=0;
  if (p && !StrCmp(p,"unchanged suffix") && MSize(p)>=StrLen(p)+1)
    result=1;
  Free(p);
  "ScaleIndent allocation %d\n",result;
}

ScaleIndentAllocationProbe;
