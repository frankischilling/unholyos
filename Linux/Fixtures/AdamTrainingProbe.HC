Bool AdamTrainingSource(U8 *name)
{
  CHashFun *fun=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *path;
  Bool res;
  if (!fun || !fun->exe_addr)
    return FALSE;
  path=SrcFileName(fun->exe_addr,64);
  res=path && StrMatch("/Adam/Training.HC",path);
  Free(path);
  return res;
}

Bool AdamTrainingTip()
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  U8 *text;
  Bool res;
  if (!doc)
    return FALSE;
  Fs->put_doc=doc;
  Seed(12345);
  TipOfDay;
  Seed;
  Fs->put_doc=saved;
  text=DocSave(doc);
  res=text && StrMatch("Std Font",text) && StrMatch("Cyrillic Font",text) &&
      !StrMatch("extended ASCII",text) && !StrMatch("capture the scrn",text);
  Free(text);
  DocDel(doc);
  return res;
}

"Adam training %d %d %d DONE\n",AdamTrainingSource("KeyMap"),
                               AdamTrainingSource("TipOfDay"),AdamTrainingTip;
