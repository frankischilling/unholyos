// Terry A. Davis's Sup1CodeScraps. Compile the original drafts in order.
// USB uses types that survive KUSB's first compiler error.
I64 ScrapError(U8 *file,U8 *message,I64 line)
{
  I64 old=ext[EXT_DBG_RESUME],bits=0;
  I64 noreg error=0;
  CDoc *doc=DocNew,*before=Fs->put_doc;
  U8 *text,*absolute=FileNameAbs(file),*link=MStrPrint("FL:%s,%d",absolute,line),*quote;
  Fs->put_doc=doc;
  ext[EXT_DBG_RESUME]=0;
  try {
    ExeFile2(file,CCF_JUST_LOAD);
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  ext[EXT_DBG_RESUME]=old;
  Fs->put_doc=before;
  text=DocSave(doc);
  quote=MStrPrint("A=\"%s\"",link);
  if (error=='Compiler') bits|=1;
  if (StrMatch(message,text)) bits|=2;
  if (StrMatch(quote,text)) bits|=4;
  if (Ed(link,EDF_BAIL)) bits|=8;
  Free(quote);
  Free(text);
  DocDel(doc);
  Free(link);
  Free(absolute);
  return bits;
}

I64 ScrapSymbols(U8 *a,U8 *b,U8 *c,U8 *d)
{
  I64 bits=0;
  if (HashFind(a,Fs->hash_table,HTT_FUN)) bits|=1;
  if (HashFind(b,Fs->hash_table,HTT_FUN)) bits|=2;
  if (!HashFind(c,Fs->hash_table,HTT_FUN)) bits|=4;
  if (!HashFind(d,Fs->hash_table,HTT_FUN)) bits|=8;
  return bits;
}

I64 SupplementalScraps()
{
  U8 *root="::/Home/Supplemental/Sup1CodeScraps/",*extn=".HC.Z",*file;
  I64 usb,init,ide;
  CHashClass *td,*dev_cls;
  if (FileFind("B:/KUSB.HC")) {
    root="B:/";
    extn=".HC";
  }
  file=MStrPrint("%sKUSB%s",root,extn);
  init=ScrapError(file,"Invalid member at \"uncached_heap\"",92);
  Free(file);
  init|=ScrapSymbols("USBInitAll","USBAllocTD","USBFreeTD","USBAllocFrameLst")<<4;
  td=HashFind("CUSBTD",Fs->hash_table,HTT_CLASS);
  dev_cls=HashFind("CUSB",Fs->hash_table,HTT_CLASS);
  if (td && td->size==16) init|=256;
  if (dev_cls && dev_cls->size==16) init|=512;
  file=MStrPrint("%sUSB%s",root,extn);
  usb=ScrapError(file,"Undefined identifier at \";\"",75);
  Free(file);
  usb|=ScrapSymbols("StatCB","USBFreeTD","PutQH","PutFrames")<<4;
  file=MStrPrint("%sDocIDE%s",root,extn);
  ide=ScrapError(file,"Invalid lval at \"DOCT_BPT\"",275);
  Free(file);
  ide|=ScrapSymbols("IDEWaitParent","IDESetStepRange","IDEClearAllBpts","IDEGo")<<4;
  return init<<16|usb<<8|ide;
}

I64 drafts_mask=SupplementalScraps;
"Supplemental drafts %X DONE\n",drafts_mask;
