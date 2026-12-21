// Give SrcFileName a known source link, independent of the guest build.
I64 LinkHeapBody(I64 x)
{
  return x*27+14;
}

U0 LinkHeapProbe()
{
  I64 bits=0;
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CHeapCtrl *hc=HeapCtrlInit(,Fs,bp);
  CDoc *doc=DocNew;
  CDocEntry e;
  CHashFun *fun=HashFind("LinkHeapBody",Fs->hash_table,HTT_FUN);
  CDbgInfo *old;
  if (!fun)
    throw('NoSym');
  old=fun->dbg_info;
  U8 *name=fun->src_link,*st;
  fun->dbg_info=NULL;
  fun->src_link="FL:B:/LinkHeap.HC,7";
  e.user_data=doc;
  FileWrite("B:/LinkHeap.HC","abc\n",4);
  try {
    st=DirCur(,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=1;
    Fs->catch_except=TRUE;
  }
  try {
    st=DocLinkFile("BF:Genesis,1:1",hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=2;
    Fs->catch_except=TRUE;
  }
  try {
    st=DocLineRead("B:/LinkHeap.HC",1,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=4;
    Fs->catch_except=TRUE;
  }
  try {
    st=SrcFileName(&LinkHeapBody,64,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=8;
    Fs->catch_except=TRUE;
  }
  try {
    st=SrcEdLink(&LinkHeapBody,64,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=16;
    Fs->catch_except=TRUE;
  }
  try {
    st=EdOverStrikeCB(doc,&e,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=32;
    Fs->catch_except=TRUE;
  }
  try {
    st=EdAutoSaveCB(doc,&e,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=64;
    Fs->catch_except=TRUE;
  }
  try {
    st=EdFilterCB(doc,&e,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=128;
    Fs->catch_except=TRUE;
  }
  try {
    st=EdDollarCB(doc,&e,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=256;
    Fs->catch_except=TRUE;
  }
  try {
    st=EdMoreCB(doc,&e,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=512;
    Fs->catch_except=TRUE;
  }
  try {
    st=EdDollarTypeCB(doc,&e,hc);
    Free(st);
  } catch {
    if (Fs->except_ch=='OutMem') bits|=1024;
    Fs->catch_except=TRUE;
  }
  // Unlike BF, an FI link returns a string on the calling task's heap.
  st=DocLinkFile("FI:B:/LinkHeap.HC",hc);
  if (st && MHeapCtrl(st)==Fs->data_heap && !StrCmp(st,"B:/LinkHeap.HC") &&
      !Bt(&hc->locked_flags,HClf_LOCKED) && !Bt(&bp->locked_flags,BPlf_LOCKED) && !hc->used_u8s)
    bits|=2048;
  Free(st);
  fun->dbg_info=old;
  fun->src_link=name;
  DocDel(doc);
  HeapCtrlDel(hc);
  Free(bp);
  "Link heap %X DONE\n",bits;
}

LinkHeapProbe;
