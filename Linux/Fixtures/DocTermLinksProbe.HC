// Check the definitions in Terry A. Davis's DocTerm.HC and DocLink.HC.
Bool DTDefinition(U8 *name,U8 *path,I64 row,U8 *idx,I64 argc,Bool published)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *link=MStrPrint("MN:%s",name),*file=NULL,*text;
  I64 line=0,flags=0;
  if (argc) flags=1<<Ff_RET1;
  Bool ok=FALSE;

  if (f && f->exe_addr && f->arg_cnt==argc && !f->import_name &&
      f->flags==flags && ToBool(f->type&HTF_PUBLIC)==published &&
      f->idx && !StrCmp(f->idx,idx) && f->src_link && StrMatch(path,f->src_link) &&
      EdLinkCvt(link,&file,,&line,EDF_BAIL)==LK_FILE_LINE &&
      file && StrMatch(path,file) && line==row) {
    text=DocLineRead(file,line);
    if (text && StrMatch(name,text))
      ok=TRUE;
    Free(text);
  }
  if (!ok) "Missing definition %s\n",name;
  Free(file);
  Free(link);
  return ok;
}

U0 DTDefinitions()
{
  U8 *term="/Adam/DolDoc/DocTerm.HC",*link="/Adam/DolDoc/DocLink.HC";
  U8 *task="DolDoc/Task;StdOut/Task",*idx="DolDoc/Link";
  CDoc *doc=DocNew;
  CDocEntry *entry;
  I64 bits=0;
  if (DTDefinition("DocBorderNew",term,2,task,1,TRUE)) bits|=1;
  if (DTDefinition("DocTermNew",term,39,task,0,TRUE)) bits|=2;
  if (DTDefinition("PopUpTermRight",term,66,"DolDoc",1,FALSE)) bits|=4;
  if (DTDefinition("EdLeftClickLink",term,90,"DolDoc",2,FALSE)) bits|=8;
  if (DTDefinition("TermRightClickLink",term,105,"DolDoc",2,FALSE)) bits|=16;
  if (DTDefinition("DocEntryLink",link,47,idx,2,TRUE)) bits|=32;
  if (DTDefinition("DocFileEd",link,58,idx,5,FALSE)) bits|=64;
  if (DTDefinition("EdLinkCvt",link,180,idx,5,TRUE)) bits|=128;
  if (DTDefinition("DocLinkChk",link,298,idx,2,TRUE)) bits|=256;
  if (DTDefinition("DocLinkFile",link,335,idx,2,TRUE)) bits|=512;
  if (doc->left_click_link==&EdLeftClickLink && !doc->right_click_link)
    bits|=1024;
  if (DocPut->right_click_link==&TermRightClickLink)
    bits|=2048;
  // A missing symbol opens no editor or menu. Only the left click unlocks.
  entry=DocPrint(doc,"$$LK,\"Missing\",A=\"MN:DTAbsentSymbol\"$$");
  DocLock(doc);
  if (!EdLeftClickLink(doc,entry) && !DocUnlock(doc))
    bits|=4096;
  DocLock(doc);
  if (!TermRightClickLink(doc,entry) && DocUnlock(doc))
    bits|=8192;
  DocDel(doc);
  "Terminal links %X DONE\n",bits;
}
DTDefinitions;
