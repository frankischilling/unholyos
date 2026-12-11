// Execute Terry A. Davis's original Reindent on disposable HolyC source.
U0 SRIndentProbe()
{
  I64 len,i,top=-1,bottom=-1,left=-1,right=-1;
  U64 hash=0;
  CTask *child,*head=(&Fs->next_child_task)(U8 *)-offset(CTask.next_sibling_task);
  U8 *buf,*src="I64 RIAlpha(I64 x)\n"
    "{\n"
    "I64 n=0;\n"
    "if (x)\n"
    "n=1+\n"
    "2;\n"
    "else\n"
    "n=3;\n"
    "while (n) {\n"
    "if (x) {\n"
    "if (n) {\n"
    "if (x>1)\n"
    "n--;\n"
    "}\n"
    "}\n"
    "}\n"
    "return n;\n"
    "}\n"
    "I64 RIBeta(I64 x)\n"
    "{\n"
    "  if (x)\n"
    "return 1;\n"
    "return 2;\n"
    "}\n";
  FileWrite("B:/Indent.HC",src,StrLen(src));
  Reindent("B:/Indent.HC");
  child=Fs->next_child_task;
  while (child!=head) {
    if (!TaskValidate(child))
      break;
    if (!StrCmp(child->task_name,"Reindent Servant")) {
      top=child->win_top;
      bottom=child->win_bottom;
      left=child->win_left;
      right=child->win_right;
      Kill(child);
      break;
    }
    child=child->next_sibling_task;
  }
  WinFocus(Fs);
  buf=FileRead("B:/Indent.HC",&len);
  for (i=0;i<len;i++)
    hash=hash*31+buf[i];
  "        RI %d %X DONE\n",len,hash;
  "        RIB %d %d %d %d DONE\n",left,top,right,bottom;
  Free(buf);
}
SRIndentProbe;
