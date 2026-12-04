#define DWK_BORDER (SCF_CTRL|0x30)
#define DWK_FILES (SCF_CTRL|0x20)

U0 DocWindowKeyProbe()
{
  CDoc *doc=DocNew;
  CTask *task=adam_task;
  I64 flags=task->display_flags,own=Fs->display_flags;
  I64 left=task->win_left,right=task->win_right,
      top=task->win_top,bottom=task->win_bottom;
  I64 border=1<<DISPLAYf_NO_BORDER,delta=-1,bits=0;

  if (flags&border)
    delta=1;
  doc->win_task=task;
  DocPutKey(doc,CH_CTRLB,DWK_BORDER|SCF_KEY_DESC);
  if (keydev.desc && !StrCmp(keydev.desc,"Cmd /Toggle Border") &&
      task->display_flags==flags)
    bits|=1;
  DocPutKey(doc,CH_CTRLD,DWK_FILES|SCF_KEY_DESC);
  if (keydev.desc && !StrCmp(keydev.desc,"Cmd /File Manager"))
    bits|=2;
  DocPutKey(doc,CH_CTRLB,DWK_BORDER|SCF_SHIFT);
  DocPutKey(doc,CH_CTRLD,DWK_FILES|SCF_SHIFT);
  DocPutKey(doc,CH_CTRLB,DWK_BORDER|SCF_ALT);
  if (task->display_flags==flags && task->win_left==left)
    bits|=4;
  DocPutKey(doc,CH_CTRLB,DWK_BORDER);
  if (task!=Fs && Fs->display_flags==own &&
      (task->display_flags^flags)==border &&
      task->win_left==left+delta && task->win_right==right-delta &&
      task->win_top==top+delta && task->win_bottom==bottom-delta)
    bits|=8;
  DocPutKey(doc,CH_CTRLB,DWK_BORDER);
  if (task->display_flags==flags && task->win_left==left &&
      task->win_right==right && task->win_top==top && task->win_bottom==bottom)
    bits|=16;
  DocDel(doc);
  "Window Keys %X\n",bits;
}

U0 DocWindowKeyOpen()
{
  CDoc *doc=DocNew;
  U8 *text;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"Window key document");
  DocEd(doc);
  text=DocSave(doc);
  "Window edit %d\n",text && !StrCmp(text,"Window key documentz");
  Free(text);
  DocDel(doc);
}

U0 DocWindowKeyAddrs()
{
  "WINKEYPTR %X %X %X\n",&Fs->display_flags,&Fs->put_doc,&Fs->display_doc;
}

DocWindowKeyProbe;
