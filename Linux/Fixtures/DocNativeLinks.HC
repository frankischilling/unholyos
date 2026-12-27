// Keep the live HolyC source link and exercise the native DVD fallback.
Bool NativeLinkRow(U8 *link,U8 *path,U8 *signature,CHashFun *f=NULL)
{
  U8 *saved,*file=NULL,*text;
  I64 kind=-1,line=0;
  Bool ok=FALSE;
  if (f) {
    saved=f->src_link;
    f->src_link=NULL;
  }
  try {
    kind=EdLinkCvt(link,&file,,&line,EDF_BAIL);
  } catch {
    Fs->catch_except=TRUE;
  }
  if (f)
    f->src_link=saved;
  if (kind==LK_FILE_LINE && file && *file==blkdev.boot_drv_let &&
      StrMatch(path,file) && line>0) {
    text=DocLineRead(file,line);
    if (text && StrMatch(signature,text))
      ok=TRUE;
    Free(text);
  }
  if (!ok) "Wrong row %s %s %d\n",link,file,line;
  Free(file);
  return ok;
}

Bool NativeLinkPair(U8 *name,U8 *base)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *link=MStrPrint("MN:%s",name),*entry=MStrPrint("MN:%sCpp",name);
  U8 *path=MStrPrint(":/Adam/DolDoc/%s.UCPP",base);
  U8 *hc=MStrPrint(":/Doc/Source/Adam/DolDoc/%s.HC",base);
  U8 *body=MStrPrint("%s(",name),*adapter=MStrPrint("%sCpp(",name);
  Bool ok=f && f->src_link && NativeLinkRow(link,path,body,f) &&
          NativeLinkRow(entry,path,adapter) && NativeLinkRow(link,hc,body);
  Free(link);Free(entry);
  Free(path);Free(hc);
  Free(body);Free(adapter);
  return ok;
}

// DolDocOverview.DD supplies an address in the loaded kernel. Its
// instruction can change when the code before it changes size.
Bool NativeAddressRow()
{
  U8 *pc=0x11000,*path=SrcFileName(pc,64),*file=NULL,*text;
  I64 row=SrcLineNum(pc,64),line=0;
  Bool ok=FALSE;
  if (EdLinkCvt("AD:0x11000",&file,,&line,EDF_BAIL)==LK_FILE_LINE &&
      path && file && *file==blkdev.boot_drv_let && !StrCmp(path,file) &&
      line>0 && line==row) {
    text=DocLineRead(file,line);
    ok=text && *text;
    Free(text);
  }
  if (!ok) "Wrong address row %s %d %s %d\n",path,row,file,line;
  Free(file);
  Free(path);
  return ok;
}

// KExcept records the jump after the C++ call. The whole E9 instruction
// belongs to the adapter even though its return label is public.
Bool NativeTaskReturn(U8 *pc,I64 offset,U8 *path,U8 *signature)
{
  I64 i;
  U8 *link;
  Bool ok=TRUE;
  pc+=offset;
  if (*pc!=0xE9)
    return FALSE;
  for (i=0;i<5;i+=4) {
    link=MStrPrint("AD:0x%X",pc+i);
    if (!NativeLinkRow(link,path,signature)) ok=FALSE;
    Free(link);
  }
  return ok;
}

U0 DocNativeLinks()
{
  I64 bits=0;
  CDoc *doc;
  if (NativeLinkPair("DocRead","DocFile")) bits|=1;
  if (NativeLinkPair("DocBinPtrRst","DocBin")) bits|=2;
  if (NativeLinkPair("DocDataScan","DocForm")) bits|=4;
  if (NativeLinkPair("DocFileEd","DocLink")) bits|=8;
  if (NativeLinkPair("PrsDollarCmd","DocPlain")) bits|=16;
  if (NativeLinkRow("MN:AMATH_INVERSE",":/Adam/AMath.inc","%macro AMATH_INVERSE 2"))
    bits|=32;
  if (NativeLinkRow("MN:KCFG_FIELD",":/Kernel/KCfgMembers.inc","#define KCFG_FIELD("))
    bits|=64;
  doc=DocRead("::/Compiler/KernelDefines.inc");
  if (doc && doc->flags&DOCF_PLAIN_TEXT && doc->flags&DOCF_NO_CURSOR &&
      DocFind(doc,,"ST_WARN_ST"))
    bits|=128;
  DocDel(doc);
  if (NativeAddressRow) bits|=256;
  if (NativeTaskReturn(&Spawn,15,":/Kernel/KTask.asm","HOLYC_CPP SpawnHC,"))
    bits|=512;
  if (NativeTaskReturn(&SpawnQue,15,":/Kernel/MultiProc.asm","HOLYC_CPP SpawnQueHC,"))
    bits|=1024;
  if (NativeTaskReturn(&JobQue,19,":/Kernel/MultiProc.asm","HOLYC_CPP JobQueHC,"))
    bits|=2048;
  "Native link rows %X DONE\n",bits;
}

DocNativeLinks;
