Bool KHCheck(I64 ch,I64 sc,U8 *desc)
{
  U8 *path;
  Bool ok;
  *keydev.desc=0;
  keydev.hndlr=NULL;
  PutKey(ch,sc|SCF_KEY_DESC);
  path=SrcFileName(keydev.hndlr,512);
  ok=!StrCmp(keydev.desc,desc)&&keydev.hndlr&&path&&
      FileFind(path,,FUF_Z_OR_NOT_Z)&&SrcLineNum(keydev.hndlr,512)>0;
  Free(path);
  return ok;
}

U0 KHProbe()
{
  I64 mask=0;
  if (KHCheck(CH_CTRLB,SCF_CTRL,"Cmd /Toggle Border")) mask|=1;
  if (KHCheck('a',0,"Char  /'a'")) mask|=2;
  if (KHCheck(CH_BACKSPACE,SCF_ALT,"Edit/Undo")) mask|=4;
  if (KHCheck(CH_CTRLU,SCF_CTRL,"Dol /Underline On")) mask|=8;
  "        KH %d DONE\n",mask;
}
KHProbe;
