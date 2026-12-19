// Terry A. Davis's Kernel/KernelC.HH and Kernel/BlkDev/DskStrA.HC.
Bool PathDecl(U8 *name,I64 addr,I64 cnt,Bool pub,U8 *file,I64 line,
        U8 *idx="File/FileNames")
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *src=MStrPrint("/%s.HC.Z,%d",file,line);
  I64 flags=0;
  if (cnt) flags=1<<Ff_RET1;
  Bool ok=f && f->exe_addr==addr && f->arg_cnt==cnt && !f->import_name &&
        !!(f->type&HTF_PUBLIC)==pub && f->flags==flags &&
        f->idx && !StrCmp(f->idx,idx) &&
        f->src_link && StrMatch(src,f->src_link);
  Free(src);
  return ok;
}

U0 PathDeclProbe()
{
  I64 bits=0;
  if (PathDecl("Cd2DirEntry",&Cd2DirEntry,2,FALSE,"DskStrA",221)) bits|=1<<0;
  if (PathDecl("DirCur",&DirCur,2,TRUE,"DskStrA",281)) bits|=1<<1;
  if (PathDecl("DirFile",&DirFile,3,TRUE,"DskStrA",294)) bits|=1<<2;
  if (PathDecl("DirNameAbs",&DirNameAbs,1,TRUE,"DskStrA",108)) bits|=1<<3;
  if (PathDecl("DrvIsWritable",&DrvIsWritable,2,TRUE,"DskDrv",206)) bits|=1<<4;
  if (PathDecl("ExtChg",&ExtChg,2,TRUE,"DskStrA",203)) bits|=1<<5;
  if (PathDecl("ExtDft",&ExtDft,2,TRUE,"DskStrA",212)) bits|=1<<6;
  if (PathDecl("FileExtDot",&FileExtDot,1,TRUE,"DskStrA",1)) bits|=1<<7;
  if (PathDecl("FileExtRem",&FileExtRem,2,TRUE,"DskStrA",10)) bits|=1<<8;
  if (PathDecl("FileNameAbs",&FileNameAbs,2,TRUE,"DskStrA",171)) bits|=1<<9;
  if (PathDecl("FileNameChk",&FileNameChk,1,TRUE,"DskStrA",249)) bits|=1<<10;
  if (PathDecl("FilesFindMatch",&FilesFindMatch,3,TRUE,"DskStrA",40)) bits|=1<<11;
  if (PathDecl("IsDir",&IsDir,1,TRUE,"DskDirB",87)) bits|=1<<12;
  if (PathDecl("IsDotC",&IsDotC,1,TRUE,"DskStrA",31)) bits|=1<<13;
  if (PathDecl("IsDotZ",&IsDotZ,1,TRUE,"DskStrA",22)) bits|=1<<14;
  if (PathDecl("PutDirLink",&PutDirLink,2,TRUE,"DskDirA",197)) bits|=1<<15;
  if (PathDecl("PutFileLink",&PutFileLink,4,TRUE,"DskDirA",160)) bits|=1<<16;
  if (PathDecl("ToFileLine",&ToFileLine,3,TRUE,"EdLite",303)) bits|=1<<17;
  if (PathDecl("ToggleZorNotZ",&ToggleZorNotZ,1,TRUE,"DskStrA",265)) bits|=1<<18;
  if (PathDecl("FileNameTmpTxt",&FileNameTmpTxt,0,TRUE,"DskStrA",276,
        "File/FileNames;Misc")) bits|=1<<19;
  if (PathDecl("Cd",&Cd,2,TRUE,"DskDirB",9,
        "File/Cmd Line (Typically);Cmd Line (Typically)")) bits|=1<<20;
  if (PathDecl("Del",&Del,4,TRUE,"DskCopy",82,
        "File/Cmd Line (Typically);Cmd Line (Typically)")) bits|=1<<21;
  if (PathDecl("Dir",&Dir,2,TRUE,"DskDirB",102,
        "File/Cmd Line (Typically);Cmd Line (Typically)")) bits|=1<<22;
  if (PathDecl("DirMk",&DirMk,2,TRUE,"DskDirB",162,
        "File/Cmd Line (Typically);Cmd Line (Typically)")) bits|=1<<23;
  if (PathDecl("Drv",&Drv,1,TRUE,"DskDrv",263,
        "File/Cmd Line (Typically);Cmd Line (Typically)")) bits|=1<<24;
  if (PathDecl("DskChg",&DskChg,1,TRUE,"DskDrv",237,
        "File/Cmd Line (Typically);Cmd Line (Typically)")) bits|=1<<25;
  if (PathDecl("HomeSet",&HomeSet,1,TRUE,"DskDirB",1,
        "File/Cmd Line (Typically);Cmd Line (Typically)")) bits|=1<<26;
  if (PathDecl("DrvMap",&DrvMap,2,TRUE,"DskDrv",252,
        "File/Cmd Line (Typically);Cmd Line (Typically);Install")) bits|=1<<27;
  if (PathDecl("DrvRep",&DrvRep,0,TRUE,"DskDrv",331,
        "Info;File/Cmd Line (Typically);Cmd Line (Typically);Install")) bits|=1<<28;
  "Path declarations %X DONE\n",bits;
}

PathDeclProbe;
