Bool AdamTextBaseSources()
{
  U8 *name="TextChar\0TextLenStr\0TextLenAttrStr\0TextLenAttr\0"
           "TextPrint\0TextBorder\0TextRect\0";
  CHashFun *fun;
  for (;*name;name+=StrLen(name)+1) {
    fun=HashFind(name,Fs->hash_table,HTT_FUN);
    if (!fun || !fun->src_link || !StrMatch("/Adam/Gr/GrTextBase.HC",fun->src_link))
      return FALSE;
  }
  return !!FileFind("::/Doc/TextBase.DD.Z");
}

U0 AdamTextBaseProbe()
{
  CTask *task=CAlloc(sizeof(CTask));
  U32 *dst=gr.text_base+2*TEXT_COLS+2;
  U32 saved[9],cells[4],top_left;
  I64 i,j,flags,checks=0;
  if (AdamTextBaseSources) checks|=1;
  task->win_left=2;
  task->win_right=4;
  task->win_top=2;
  task->win_bottom=4;
  cells[0]=0x1E41;
  cells[1]=0x2F42;
  cells[2]=0x3043;
  cells[3]=0x4144;
  flags=GetRFlags;
  CLI
  for (i=0;i<3;i++)
    for (j=0;j<3;j++)
      saved[i*3+j]=dst[i*TEXT_COLS+j];
  top_left=gr.text_base[0];

  if (!TextChar(task,FALSE,-1,0,0x1E58) &&
      TextChar(task,TRUE,-1,0,dst[-1]) &&
      TextChar(task,FALSE,0,0,0x1E58) && dst[0]==0x1E58)
    checks|=2;
  if (TextLenStr(task,-2,0,5,0x1E00,"ABCDE") &&
      dst[0]==0x1E43 && dst[1]==0x1E44 && dst[2]==0x1E45 &&
      TextLenAttrStr(task,-1,0,4,cells) &&
      dst[0]==cells[1] && dst[1]==cells[2] && dst[2]==cells[3] &&
      !TextLenAttrStr(task,0,3,4,cells))
    checks|=4;
  dst[0]=dst[2]=0;
  dst[1]=0x1E58;
  if (TextLenAttr(task,0,0,3,0x2F00) &&
      dst[0]==0x2F00 && dst[1]==0x1E58 && !dst[2])
    checks|=8;
  TextPrint(task,0,0,0x1E,"%s%d","B",7);
  if (dst[0]==0x1E42 && dst[1]==0x1E37) checks|=16;
  TextBorder(task,1,1,1,1,0x1E,TRUE);
  if (dst[0]==0x1E00+text.border_chars[7] &&
      dst[2]==0x1E00+text.border_chars[9] &&
      dst[1+2*TEXT_COLS]==0x1E00+text.border_chars[3] &&
      dst[TEXT_COLS]==0x1E00+text.border_chars[5])
    checks|=32;
  TextRect(-2,0,-2,0,0x1F56);
  TextRect(1,0,0,0,0x1F58);
  if (gr.text_base[0]==0x1F56) checks|=64;

  for (i=0;i<3;i++)
    for (j=0;j<3;j++)
      dst[i*TEXT_COLS+j]=saved[i*3+j];
  gr.text_base[0]=top_left;
  SetRFlags(flags);
  Free(task);
  "Adam text base %X DONE\n",checks;
}

AdamTextBaseProbe;
