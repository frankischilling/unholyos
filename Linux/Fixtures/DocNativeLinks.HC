// Keep the live HolyC source link and exercise the native DVD fallback.
Bool NativeLinkRow(U8 *link,U8 *path,U8 *signature,CHashSrcSym *f=NULL)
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
  U8 *hc=MStrPrint(":/Adam/DolDoc/%s.HC",base);
  U8 *body=MStrPrint("%s(",name),*adapter=MStrPrint("%sCpp(",name);
  Bool ok=f && f->src_link && NativeLinkRow(link,path,body,f) &&
          NativeLinkRow(entry,path,adapter) && NativeLinkRow(link,hc,body);
  Free(link);Free(entry);
  Free(path);Free(hc);
  Free(body);Free(adapter);
  return ok;
}

Bool NativeTrainingBytes(U8 *pc,I64 size,U8 *name)
{
  U8 *link,*sig=MStrPrint("HOLYC_COMMAND %sHC,",name);
  I64 i;
  Bool ok=TRUE;
  for (i=0;i<size;i++) {
    link=SrcEdLink(pc+i,1);
    if (!link || !NativeLinkRow(link,":/Adam/Training.asm",sig)) ok=FALSE;
    Free(link);
  }
  Free(sig);
  return ok;
}

// Adam compiled this function before binding it to Training.asm.
// Check both bodies even when DolDocOverview's address moves elsewhere.
Bool NativeTrainingRow(U8 *name,I64 size)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *pc,*link,*sig,*src,*old;
  Bool ok;
  if (!f || !f->dbg_info) return FALSE;
  pc=f->exe_addr;
  old=f->dbg_info->body[0];
  if (!old || old==pc || *pc!=0x55 || pc[size-1]!=0xC3) return FALSE;
  sig=MStrPrint("%s(",name);
  link=MStrPrint("MN:%s",name);
  ok=NativeLinkRow(link,":/Adam/Training.HC",sig);
  Free(link);
  link=SrcEdLink(pc,1);
  if (!link || !NativeLinkRow(link,":/Adam/Training.HC",sig)) ok=FALSE;
  Free(link);
  src=SrcFileName(old,1);
  if (!src || !StrMatch(":/Adam/Training.HC",src)) ok=FALSE;
  Free(src);Free(sig);
  if (!NativeTrainingBytes(pc+1,size-1,name)) ok=FALSE;
  return ok;
}

// An address inside an _extern still names its HolyC declaration.
Bool NativeExternRow(U8 *name,U8 *path,I64 row,I64 offset,U8 *signature)
{
  CHashFun *fun=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *file,*link,*src,*pc;
  Bool ok;
  if (!fun || !fun->src_link || fun->dbg_info || !(fun->flags&(1<<Ff__EXTERN)))
    return FALSE;
  pc=fun->exe_addr+offset;
  file=SrcFileName(pc,1);
  link=SrcEdLink(pc,1);
  src=MStrPrint("FL:%c%s,%d",blkdev.boot_drv_let,path,row);
  ok=file && link && *file==blkdev.boot_drv_let && !StrCmp(file+1,path) &&
     !StrCmp(link,src) && !StrCmp(fun->src_link,src) && SrcLineNum(pc,1)==row &&
     NativeLinkRow(link,path,signature);
  Free(file);Free(link);Free(src);
  link=MStrPrint("AD:0x%X",pc);
  if (!NativeLinkRow(link,path,signature)) ok=FALSE;
  Free(link);
  return ok;
}

U0 NativeExternRows()
{
  U8 *path=":/Kernel/Mem/MAllocFree.HC.Z";
  I64 bits=0;
  if (NativeExternRow("MAlloc",path,387,0,"MAlloc(")) bits|=1;
  if (NativeExternRow("MAlloc",path,387,1,"MAlloc(")) bits|=2;
  if (NativeExternRow("MAlloc",path,387,0x100,"MAlloc(")) bits|=4;
  if (NativeExternRow("Free",path,383,1,"Free(")) bits|=8;
  if (NativeExternRow("MSize",path,384,1,"MSize(")) bits|=16;
  if (NativeExternRow("MemSetI64",":/Kernel/KernelB.HH",173,1,"I64cnt")) bits|=32;
  "External rows %X DONE\n",bits;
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

Bool NativeCodeRow(U8 *pc,I64 offset,U8 byte,U8 *path,U8 *signature)
{
  U8 *link=MStrPrint("AD:0x%X",pc+offset);
  Bool ok=pc[offset]==byte && NativeLinkRow(link,path,signature);
  Free(link);
  return ok;
}

// Check both sides of the boundary between the public adapter and LexBootDbg.
Bool NativeAssemblyRows()
{
  CHashExport *idle=HashFind("SYS_IDLE_PT",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  U8 *utils=":/Kernel/KUtils.asm",*ex=":/Compiler/CExcept.asm";
  U8 *print=":/Kernel/StrPrint.asm",*call=&StrPrint,*invoke;
  call-=34;
  if (*call!=0xE8)
    return FALSE;
  invoke=call+5+*(call+1)(I32 *);
  return idle && NativeCodeRow(idle->val,-1,0xF4,":/Kernel/Sched.asm","HLT") &&
    NativeCodeRow(&BlkWrite,-1,0xC3,utils,"BLK_TRANSFER BlkReadHC,") &&
    NativeCodeRow(&BlkWriteZero,-1,0xC3,utils,"BLK_TRANSFER BlkWriteHC,") &&
    NativeCodeRow(call,0,0xE8,print,"HC_INVOKE_USER") &&
    NativeCodeRow(invoke,33,0xFF,":/Kernel/KernelA.inc","RDX") &&
    NativeCodeRow(&StrPrint,-29,0xE9,print,"HC_INVOKE_LEAVE") &&
    NativeCodeRow(&StrPrint,-24,0x55,print,"PUSH") &&
    NativeCodeRow(&StrPrint,-1,0xC3,print,"RET") &&
    NativeCodeRow(&LexExcept,120,0x55,ex,"PUSH") &&
    NativeCodeRow(&LexExcept,127,0xE8,ex,"ThrowHC") &&
    NativeCodeRow(&LexExcept,133,0x0B,ex,"UD2") &&
    NativeCodeRow(&LexExcept,134,0x6A,ex,"PUSH") &&
    NativeCodeRow(&LexExcept,142,0xC3,ex,"RET");
}

// Check the first and last byte of both return jumps. SpawnQue uses
// a short jump to the return shared with JobQue.
Bool NativeTaskReturn(U8 *pc,I64 offset,U8 *path,U8 *signature,Bool short_jmp=FALSE)
{
  I64 i,last=4;
  U8 *link;
  Bool ok=TRUE;
  pc+=offset;
  if (short_jmp) {
    if (*pc!=0xEB)
      return FALSE;
    last=1;
  } else if (*pc!=0xE9)
    return FALSE;
  for (i=0;i<=last;i+=last) {
    link=MStrPrint("AD:0x%X",pc+i);
    if (!NativeLinkRow(link,path,signature)) ok=FALSE;
    Free(link);
  }
  return ok;
}

// DskPrt prints its warning before checking the device type. Only
// exercise that early return on the read-only boot DVD.
Bool NativePartitionLink()
{
  I64 let=blkdev.boot_drv_let,num=0;
  CBlkDev *bd=Let2BlkDev(let,FALSE);
  CDoc *doc,*old=Fs->put_doc;
  CDocEntry *e;
  U8 *link;
  if (!bd || bd->type!=BDT_ATAPI)
    return FALSE;
  Fs->put_doc=doc=DocNew("::/Doc/FileMgr.DD");
  try {
    DskPrt(let,0.25);
  } catch {
    Fs->catch_except=TRUE;
  }
  Fs->put_doc=old;
  for (e=doc->head.next;e!=doc;e=e->next)
    if (link=DocEntryLink(doc,e)) {
      if (!StrCmp(e->tag,"BootMHDZero") && !StrCmp(link,"MN:BootMHDZero") &&
          DocLinkChk(doc,link) &&
          NativeLinkRow(link,":/Adam/Opt/Boot/BootMHDIns.HC","U0 BootMHDZero("))
        num++;
      Free(link);
    }
  DocDel(doc);
  return num==1 && NativeLinkRow("MN:BootMHDZeroCpp",
      ":/Adam/Opt/Boot/BootMHDIns.UCPP","void BootMHDZeroCpp(");
}

// The first link in Terry A. Davis's TextDemo.HC has no A= flag.
// Keep the parsed tag and compare both destinations to the explicit BF.
Bool NativeTextLinks()
{
  CDoc *doc=DocNew("::/Demo/DolDoc/TextDemo.HC"),*old=Fs->put_doc;
  CDocEntry *e;
  I64 n=0,hits=0,book;
  U8 *link,*file,*verse;
  Fs->put_doc=doc;
  try {
    ExeFile("::/Demo/DolDoc/TextDemo.HC");
  } catch {
    Fs->catch_except=TRUE;
  }
  Fs->put_doc=old;
  for (e=doc->head.next;e!=doc;e=e->next)
    if (link=DocEntryLink(doc,e)) {
      file=verse=NULL;
      if (!StrCmp(e->tag,"Genesis,1:1") &&
          ((!n && !StrCmp(link,"Genesis,1:1")) || (n && !StrCmp(link,"BF:Genesis,1:1"))) &&
          EdLinkCvt(link,&file,&verse,&book,EDF_BAIL)==LK_BIBLE_FIND &&
          file && *file==blkdev.boot_drv_let && !StrCmp(file+2,"/Misc/Bible.TXT.Z") &&
          book==297 && verse && !StrCmp(verse,"1:1") && DocLinkChk(doc,link))
        hits++;
      n++;
      Free(verse);Free(file);Free(link);
    }
  DocDel(doc);
  return n==2 && hits==2 && EdLinkCvt("1 Kings,6:21")==LK_BIBLE_FIND &&
         EdLinkCvt("FI:Genesis,1:1")==LK_FILE &&
         EdLinkCvt("Missing,1:1")==LK_FILE && EdLinkCvt("Genesis,1:")==LK_FILE &&
         EdLinkCvt("Genesis,0:1")==LK_FILE && EdLinkCvt("Genesis,1:1.HC")==LK_FILE;
}

// The kernel exports these labels without a function declaration in
// KernelB.HH or KernelC.HH. The name, entry and body have different rows.
I64 NativeKernelRows(U8 *name,U8 *base,Bool command=FALSE,Bool local_asm=FALSE)
{
  CHashTable *table=adam_task->hash_table;
  CHashExport *e=HashSingleTableFind(name,table,HTT_EXPORT_SYS_SYM);
  I64 ok=0;
  U8 *link,*path,*s,*pc,*file;
  if (!e || !e->val || HashFind(name,table,HTT_FUN)) return 0;
  link=MStrPrint("MN:%s",name);
  path=MStrPrint(":/Kernel/%s.HC",base);
  s=MStrPrint("%s(",name);
  if (NativeLinkRow(link,path,s)) ok|=1;
  Free(link);Free(path);Free(s);
  pc=e->val;
  link=MStrPrint("AD:0x%X",pc);
  if (local_asm) path=MStrPrint(":/Kernel/%s.asm",base);
  else path=StrNew(":/Kernel/KUtils.asm");
  if (command) s=MStrPrint("HOLYC_COMMAND %sHC,",name);
  else s=MStrPrint("HOLYC_CPP %sHC,",name);
  if (NativeLinkRow(link,path,s)) ok|=2;
  Free(link);Free(path);Free(s);
  link=MStrPrint("MN:%sCpp",name);
  path=MStrPrint(":/Kernel/%s.UCPP",base);
  s=MStrPrint("%sCpp(",name);
  if (NativeLinkRow(link,path,s)) ok|=4;
  // HC_COMMAND_1 and the regular kernel prologue both take one CALL.
  if (pc[0]==0xE8 && pc[5]==0xE8) {
    pc+=10+*(pc+6)(I32 *);
    file=SrcFileName(pc,1);
    if (file && !StrCmp(file+1,path) && SrcLineNum(pc,1)>0) ok|=8;
    Free(file);
  }
  Free(link);Free(path);Free(s);
  return ok;
}

Bool NativeAdamRow(U8 *name,U8 *base,Bool command=FALSE,Bool doc=FALSE,
                   Bool suffix=TRUE)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *link,*path,*sig,*pc;
  U8 *dir="God",*adapter=":/Adam/God/MakeGod.asm";
  Bool ok;
  if (!f || !f->exe_addr || !f->src_link) return FALSE;
  pc=f->exe_addr;
  if (doc) {
    dir="DolDoc";
    if (!StrCmp(base,"DocNew"))
      adapter=":/Adam/DolDoc/DocNew.asm";
    else
      adapter=":/Adam/DolDoc/DocRecalc.asm";
  }
  path=MStrPrint(":/Adam/%s/%s.HC",dir,base);
  sig=MStrPrint("%s(",name);
  link=MStrPrint("MN:%s",name);
  ok=NativeLinkRow(link,path,sig);
  Free(path);Free(sig);
  path=MStrPrint(":/Adam/%s/%s.UCPP",dir,base);
  if (suffix) sig=MStrPrint("%sCpp(",name);
  else sig=MStrPrint("%s(",name);
  if (!NativeLinkRow(link,path,sig,f)) ok=FALSE;
  Free(link);Free(path);Free(sig);
  link=SrcEdLink(pc+1,1);
  if (command) sig=MStrPrint("HOLYC_COMMAND %sHC,",name);
  else sig=MStrPrint("HOLYC_CPP %sHC,",name);
  if (!link || !NativeLinkRow(link,adapter,sig)) ok=FALSE;
  Free(link);Free(sig);
  return ok;
}

U0 DocNativeLinks()
{
  I64 bits=0;
  CDoc *doc;
  if (NativeLinkPair("DocRead","DocFile")) bits|=1;
  if (NativeLinkPair("DocBinPtrRst","DocBin")) bits|=2;
  if (NativeLinkPair("DocDataFmt","DocForm") &&
      NativeLinkPair("DocDataScan","DocForm")) bits|=4;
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
  if (NativeTaskReturn(&Spawn,24,":/Kernel/KTask.asm","HOLYC_CPP SpawnHC,") &&
      NativeTaskReturn(&Spawn,34,":/Kernel/KTask.asm","HOLYC_CPP SpawnHC,"))
    bits|=512;
  if (NativeTaskReturn(&SpawnQue,24,":/Kernel/MultiProc.asm","HOLYC_CPP SpawnQueHC,") &&
      NativeTaskReturn(&SpawnQue,34,":/Kernel/MultiProc.asm","HOLYC_CPP SpawnQueHC,",TRUE))
    bits|=1024;
  if (NativeTaskReturn(&JobQue,28,":/Kernel/MultiProc.asm","HOLYC_CPP JobQueHC,") &&
      NativeTaskReturn(&JobQue,38,":/Kernel/MultiProc.asm","HOLYC_CPP JobQueHC,"))
    bits|=2048;
  if (NativePartitionLink) bits|=4096;
  if (NativeTextLinks) bits|=8192;
  if (NativeAssemblyRows) bits|=16384;
  "Native link rows %X DONE\n",bits;
  NativeExternRows;
  bits=0;
  if (NativeKernelRows("Bcd2Bin","KDate")==15) bits|=1;
  if (NativeKernelRows("NowDateTimeStruct","KDate")==15) bits|=2;
  if (NativeKernelRows("CFileNameTo","BlkDev/DskStrB")==15) bits|=4;
  if (NativeKernelRows("DirEntryCompareClus","BlkDev/DskDirA")==15) bits|=8;
  if (NativeKernelRows("DirEntryCompareName","BlkDev/DskDirA")==15) bits|=16;
  if (NativeKernelRows("DirFilesFlatten","BlkDev/DskDirA",TRUE)==15) bits|=32;
  if (NativeKernelRows("DirFilesSort","BlkDev/DskDirA",TRUE)==15) bits|=64;
  if (NativeKernelRows("RedSeaValidate","BlkDev/FileSysRedSea",TRUE,TRUE)==15) bits|=128;
  "Kernel label rows %X DONE\n",bits;
  bits=0;
  // Include each adapter's callback into the caller's HolyC frame.
  if (NativeTrainingRow("KeyMapFamily",142)) bits|=1;
  if (NativeTrainingRow("KeyMap",130)) bits|=2;
  if (NativeTrainingRow("TipOfDay",130)) bits|=4;
  "Training rows %X DONE\n",bits;
  bits=0;
  if (NativeAdamRow("GodInit","HolySpirit",TRUE)) bits|=1;
  if (NativeAdamRow("GodDoodle","GodDoodle")) bits|=2;
  if (NativeAdamRow("GodSong","GodSong")) bits|=4;
  if (NativeAdamRow("BibleVerse","GodBible")) bits|=8;
  "God entry rows %X DONE\n",bits;
  bits=0;
  if (NativeAdamRow("DocHighlight","DocHighlight",,TRUE,FALSE)) bits|=1;
  if (NativeAdamRow("DocWordWrapDel","DocRecalc",TRUE,TRUE,FALSE)) bits|=2;
  if (NativeAdamRow("DocRecalcXY","DocRecalc",,TRUE)) bits|=4;
  if (NativeAdamRow("DocSplitTag","DocRecalc",TRUE,TRUE)) bits|=8;
  if (NativeAdamRow("DocWordWrapAdd","DocRecalc",TRUE,TRUE)) bits|=16;
  if (NativeAdamRow("DocTmpAttr","DocRecalc",,TRUE)) bits|=32;
  if (NativeAdamRow("DocRecalc","DocRecalc",TRUE,TRUE,FALSE)) bits|=64;
  if (NativeAdamRow("DocEntryRun","DocRun",TRUE,TRUE,FALSE)) bits|=128;
  if (NativeAdamRow("DocEntryDel","DocNew",TRUE,TRUE)) bits|=256;
  "Layout rows %X DONE\n",bits;
}

DocNativeLinks;

Bool HeapClassRow(U8 *name)
{
  CHashSrcSym *sym=HashFind(name,Fs->hash_table,HTT_CLASS);
  U8 *link=MStrPrint("MN:%s",name),*sig=MStrPrint("struct %s",name);
  Bool ok=sym && sym->src_link && NativeLinkRow(link,":/Kernel/KernelA.UHPP",sig,sym) &&
          sym->src_link;
  Free(link);
  Free(sig);
  return ok;
}

"Heap class rows %d DONE\n",HeapClassRow("CMemUnused") && HeapClassRow("CMemUsed");

// The dollar command must stay literal when DocType inserts a source file.
U0 NativeSourceType()
{
  I64 i,ok=0;
  CDoc *doc;
  CDocEntry *e;
  U8 *name,*src="$$LK,\"sample\",A=\"MN:Ed\"$$";
  U8 *ext[10];
  ext[0]="UCPP";
  ext[1]="UHPP";
  ext[2]="UCPP.Z";
  ext[3]="UHPP.Z";
  ext[4]="cpp";
  ext[5]="hpp";
  ext[6]="asm";
  ext[7]="inc";
  ext[8]="uCpP";
  ext[9]="uHpP.Z";
  for (i=0;i<10;i++) {
    name=MStrPrint("B:/SrcType.%s",ext[i]);
    if (FileFind(name) || !FileWrite(name,src,StrLen(src))) {
      Free(name);
      break;
    }
    doc=DocNew;
    if (DocType(doc,name,0)) {
      e=doc->head.next;
      if (e!=doc && e->next==doc && e->type_u8==DOCT_TEXT && !StrCmp(e->tag,src))
        Bts(&ok,i);
    }
    DocDel(doc);
    Del(name,,,FALSE);
    Free(name);
  }
  "Native source text %X DONE\n",ok;
}
NativeSourceType;
