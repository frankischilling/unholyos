// Terry A. Davis's HDInstall.HC loads the driver in Adam and scans in the caller.
Bool HDLayout()
{
  return DFT_CACHE_LINE_WIDTH==128 && sizeof(CSema)==128 &&
         SEMA_DEBUG==0 && SEMA_RECORD_MACRO==1 &&
         SEMA_SYS_TIMER==2 && SEMA_SYS_DATE==3 &&
         SEMA_DBG_MODE==4 && SEMA_SND==5 &&
         SEMA_HEAPLOG_ACTIVE==6 && SEMA_HEAPLOG_LOCK==7 &&
         SEMA_REFRESH_IN_PROGRESS==8 && SEMA_FLUSH_VGA_IMAGE==9 &&
         SEMA_SINGLE_USER==10 && SEMA_DSK_CACHE==11 &&
         SEMA_FAR_CALL32==12 && SEMA_DEV_MEM==13 &&
         SEMA_VGA==14 && SEMA_UPDATE_WIN_Z_BUF==15 &&
         SEMA_TT==16 && SEMA_MUTE==17 &&
         SEMA_JUST_PUMP_MSGS==18 && SEMA_TMBEAT==19 &&
         SEMA_FIX==20 && SEMA_SEMAS_NUM==21;
}

U0 HDDirs()
{
  DirMk("B:/Home");
  DirMk("B:/Home/Supplemental");
  DirMk("B:/Home/Supplemental/Sup1CodeScraps");
  DirMk("B:/Home/Supplemental/Sup1CodeScraps/Mem");
  DirMk("B:/Home/Supplemental/Sup1HDAudio");
  DirMk("B:/Home/Supplemental/Sup1HDAudio/Examples");
}

U0 HDFromDisc()
{
  HDDirs;
  // CopyTree2 starts at one for Sup1HDAudio and again for Examples.
  if (CopySingle("T:/Sup1Snd/SndMath.HC.Z","B:/SndMath.HC") &&
      CopySingle("T:/Sup1CodeScraps/Mem/Mem2Meg.HC.Z",
                 "B:/Home/Supplemental/Sup1CodeScraps/Mem/Mem2Meg.HC.Z") &&
      CopyTree("T:/Sup1HDAudio","B:/Home/Supplemental/Sup1HDAudio")==13)
    "HD copied 13 DONE\n";
}

Bool HDSourceAt(U8 drive,U8 *name,U8 *source,Bool shared)
{
  CHashFun *fun=HashFind(name,Fs->hash_table,HTT_FUN);
  CHashFun *other=HashFind(name,adam_task->hash_table,HTT_FUN);
  U8 *link=MStrPrint("FL:%c:/Home/Supplemental/%s",drive,source);
  Bool okay=fun && fun->src_link && !StrCmp(fun->src_link,link);
  Free(link);
  if (shared)
    return okay && fun==other;
  return okay && !other;
}

U0 HDInstallAudioProbe(U8 drive)
{
  U8 old=blkdev.boot_drv_let,*here=DirCur,*there=DirCur(adam_task),*a,*b;
  I64 bits=0;
  if (HDLayout) bits|=128;
  if (PCIClassFind(0x040300,0)<0) {
    blkdev.boot_drv_let=drive;
    try {
      if (!ExeFile("::/Home/Supplemental/Sup1HDAudio/HDInstall.HC"))
        bits|=1;
      a=DirCur;
      b=DirCur(adam_task);
      if (*a==drive && !StrCmp(a,b) && !StrCmp(a+1,":/Home/Supplemental/Sup1HDAudio"))
        bits|=2;
      Free(a);
      Free(b);
      if (HDSourceAt(drive,"Mem2MegUncachedAlloc","Sup1CodeScraps/Mem/Mem2Meg.HC,110",TRUE))
        bits|=4;
      if (HDSourceAt(drive,"HDAudioInit","Sup1HDAudio/HDAudio.HC.Z,535",TRUE))
        bits|=8;
      if (HDSourceAt(drive,"HDAudioScan","Sup1HDAudio/HDInstall.HC,6",FALSE))
        bits|=16;
      if (ExeFile("HDCfg.HC.Z",CCF_JUST_LOAD) && HashFind("HDCfg",Fs->hash_table,HTT_FUN))
        bits|=32;
    } catch {
      Fs->catch_except=TRUE;
      bits=0;
    }
    blkdev.boot_drv_let=old;
    Cd(here);
    Adam("Cd(\"%s\");",there);
    a=DirCur;
    b=DirCur(adam_task);
    if (!StrCmp(a,here) && !StrCmp(b,there))
      bits|=64;
    Free(a);
    Free(b);
  }
  Free(here);
  Free(there);
  "HD install %X DONE\n",bits;
}

Bool HDExampleLoad(U8 drive,U8 *name,U8 *entry,Bool cmd_line=FALSE)
{
  U8 *file=MStrPrint("%c:/Home/Supplemental/Sup1HDAudio/Examples/%s.HC.Z",drive,name);
  I64 ok=TRUE;
  CHashFun *f;
  // Let #if __CMD_LINE__ suppress these two entry points.
  if (cmd_line)
    ExeFile2(file);
  else
    ok=ExeFile(file,CCF_JUST_LOAD);
  f=HashFind(entry,Fs->hash_table,HTT_FUN);
  ok=ok && f && f->src_link && StrFind(file,f->src_link);
  Free(file);
  return ok;
}

Bool HDRecordError(U8 drive)
{
  CDoc *old=Fs->put_doc,*doc=DocNew;
  U8 *file=MStrPrint("%c:/Home/Supplemental/Sup1HDAudio/Examples/Record.HC.Z",drive);
  U8 *link=MStrPrint("FL:%s,54\"",file),*text;
  I64 result;
  Fs->put_doc=doc;
  try {
    result=ExeFile(file,CCF_JUST_LOAD);
  } catch {
    Fs->catch_except=TRUE;
    result=-1;
  }
  Fs->put_doc=old;
  text=DocSave(doc);
  // RecordTask redeclares its filename argument on both systems.
  result=!result && StrFind("&LexExcept MemberAdd PrsVarLst PrsStmt ",text) &&
         StrFind("Duplicate member at \"=\" ",text) && StrFind(link,text);
  Free(text);
  DocDel(doc);
  Free(link);
  Free(file);
  return result;
}

U0 HDExamplesProbe(U8 drive)
{
  CHash *p,*x,*y;
  I64 bits=0;
  p=DefineLoad("PmtF64","GetF64");
  if (HDExampleLoad(drive,"BeatFreq","BeatFreq")) bits|=1;
  HashRemDel(p,Fs->hash_table);
  if (HDExampleLoad(drive,"Chords","Chords")) bits|=2;
  if (HDExampleLoad(drive,"Echo","EchoDemo")) bits|=4;
  if (HDExampleLoad(drive,"Guitar","Guitar")) bits|=8;
  if (HDExampleLoad(drive,"PolyPhonic","PolyPhonic",TRUE)) bits|=16;
  if (HDRecordError(drive)) bits|=32;
  if (HDExampleLoad(drive,"SndScope","SndScope",TRUE)) bits|=64;
  x=DefineLoad("msx","ms.pos.x");
  y=DefineLoad("msy","ms.pos.y");
  if (HDExampleLoad(drive,"Synth","Synth")) bits|=128;
  HashRemDel(y,Fs->hash_table);
  HashRemDel(x,Fs->hash_table);
  "HD examples %X DONE\n",bits;
}
