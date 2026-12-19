// Declarations in Terry A. Davis's Adam/ABlkDev/ADskA.HC and ADskB.HC.
Bool ADskDecl(U8 *name,I64 addr,I64 cnt,Bool pub,U8 *file,I64 line,
        U8 *idx="File/Cmd Line (Typically);Cmd Line (Typically)")
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  U8 *src,*plain=NULL;
  if (!StrCmp(file,"LineRep")) {
    src=MStrPrint("/Adam/Opt/Utils/LineRep.HC.Z,%d",line);
    plain=MStrPrint("/Adam/Opt/Utils/LineRep.HC,%d",line);
  } else
    src=MStrPrint("/Adam/ABlkDev/%s.HC.Z,%d",file,line);
  Bool ok=f && f->exe_addr==addr && f->arg_cnt==cnt && !f->import_name &&
        !!(f->type&HTF_PUBLIC)==pub && f->flags==1<<Ff_RET1 &&
        f->idx && !StrCmp(f->idx,idx) &&
        f->src_link && (StrMatch(src,f->src_link) || plain && StrMatch(plain,f->src_link));
  Free(plain);
  Free(src);
  return ok;
}

U0 ADskDeclProbe()
{
  I64 bits=0;
  if (ADskDecl("DBlk",&DBlk,2,TRUE,"ADskA",2)) bits|=1<<0;
  if (ADskDecl("DClus",&DClus,3,TRUE,"ADskA",21)) bits|=1<<1;
  if (ADskDecl("Dump",&Dump,2,TRUE,"ADskA",42)) bits|=1<<2;
  if (ADskDecl("Copy",&Copy,2,TRUE,"ADskA",61)) bits|=1<<3;
  if (ADskDecl("Move",&Move,2,TRUE,"ADskA",94)) bits|=1<<4;
  if (ADskDecl("CopyTree2",&CopyTree2,4,FALSE,"ADskA",103)) bits|=1<<5;
  if (ADskDecl("CopyTree",&CopyTree,3,TRUE,"ADskA",122)) bits|=1<<6;
  if (ADskDecl("DelTreeDirs",&DelTreeDirs,1,FALSE,"ADskA",161)) bits|=1<<7;
  if (ADskDecl("DelTreeFiles",&DelTreeFiles,1,FALSE,"ADskA",177)) bits|=1<<8;
  if (ADskDecl("DelTree",&DelTree,2,TRUE,"ADskA",193)) bits|=1<<9;
  if (ADskDecl("TouchFile",&TouchFile,3,FALSE,"ADskA",207)) bits|=1<<10;
  if (ADskDecl("Touch",&Touch,4,TRUE,"ADskA",232)) bits|=1<<11;
  if (ADskDecl("DirTreeSerializeSize",&DirTreeSerializeSize,1,FALSE,"ADskB",2,"File/Internal")) bits|=1<<12;
  if (ADskDecl("DirTreeSerializeFill",&DirTreeSerializeFill,2,FALSE,"ADskB",13,"File/Internal")) bits|=1<<13;
  if (ADskDecl("DirTreeSerialize",&DirTreeSerialize,2,TRUE,"ADskB",32,"File/Internal")) bits|=1<<14;
  if (ADskDecl("DirTreeUnserialize2",&DirTreeUnserialize2,2,FALSE,"ADskB",41,"File/Internal")) bits|=1<<15;
  if (ADskDecl("DirTreeUnserialize",&DirTreeUnserialize,1,TRUE,"ADskB",56,"File/Internal")) bits|=1<<16;
  if (ADskDecl("FOFlatten",&FOFlatten,3,FALSE,"ADskB",64,"File/Program Routines")) bits|=1<<17;
  if (ADskDecl("Size1",&Size1,3,FALSE,"ADskB",80,"File/Program Routines")) bits|=1<<18;
  if (ADskDecl("Size",&Size,3,TRUE,"ADskB",103,"File/Program Routines")) bits|=1<<19;
  if (ADskDecl("FileCnt",&FileCnt,1,TRUE,"ADskB",119,"File/Program Routines")) bits|=1<<20;
  if (ADskDecl("FF",&FF,2,TRUE,"ADskB",133)) bits|=1<<21;
  if (ADskDecl("Zip",&Zip,2,TRUE,"ADskB",150)) bits|=1<<22;
  if (ADskDecl("Unzip",&Unzip,2,TRUE,"ADskB",170)) bits|=1<<23;
  if (ADskDecl("LineRep1",&LineRep1,1,FALSE,"LineRep",3,"Cmd Line (Typically)")) bits|=1<<24;
  if (ADskDecl("LineRep2",&LineRep2,2,FALSE,"LineRep",23,"Cmd Line (Typically)")) bits|=1<<25;
  if (ADskDecl("LineRep",&LineRep,2,TRUE,"LineRep",36,"Cmd Line (Typically)")) bits|=1<<26;
  if (ADskDecl("SizeRep1",&SizeRep1,2,FALSE,"LineRep",55,"Cmd Line (Typically)")) bits|=1<<27;
  if (ADskDecl("SizeRep2",&SizeRep2,2,FALSE,"LineRep",75,"Cmd Line (Typically)")) bits|=1<<28;
  if (ADskDecl("SizeRep",&SizeRep,2,TRUE,"LineRep",91,"Cmd Line (Typically)")) bits|=1<<29;
  "Adam declarations %X DONE\n",bits;
}

ADskDeclProbe;
