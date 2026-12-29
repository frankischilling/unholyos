// Read the relative CALL in each HolyC adapter independently of
// the debug data. The kernel shares its entry sequence. Compiler
// adapters inline the prologue. FileRead passes RBP and its call
// site in RCX and R8 after HC_ENTRY_3. ExePutS passes its frame and
// the address of its call to ExeCmdLine after the four HolyC arguments.
U8 *private_kpc,*private_cpc;

U8 *PrivateCall(U8 *name,I64 pos)
{
  CHashFun *sym=HashFind(name,Fs->hash_table,HTT_FUN);
  if (!sym) return NULL;
  U8 *pc=sym->exe_addr+pos;
  if (*pc!=0xE8) return NULL;
  return pc+5+*(pc+1)(I32 *);
}

I64 PrivateLocation(U8 *pc,U8 *name,U8 *path)
{
  if (!pc) return 0;
  I64 bits=0,line=SrcLineNum(pc+1,1),link_line=0;
  U8 *file=SrcFileName(pc+1,1),*link=SrcEdLink(pc+1,1),*dest=NULL,*text;
  U8 *actual=MStrPrint("%p",pc+1),*expect=MStrPrint("%s+0x0001",name);
  if (!StrCmp(actual,expect)) bits|=1;
  if (line>0 && file && !StrCmp(file+2,path) && FileFind(file,,FUF_Z_OR_NOT_Z))
    bits|=2;
  if (link && EdLinkCvt(link,&dest,,&link_line)==LK_FILE_LINE &&
      file && dest && !StrCmp(file,dest) && line==link_line) {
    text=DocLineRead(dest,line);
    if (text && *text) bits|=4;
    Free(text);
  }
  U8 *wide=SrcEdLink(pc+1,I64_MAX),*first=MStrPrint("FL:%s,1",file);
  if (SrcLineNum(pc,0)==-1 && !SrcFileName(pc,0) && !SrcEdLink(pc,0) &&
      SrcLineNum(pc+1,I64_MAX)==-1 && wide && !StrCmp(wide,first) &&
      !HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM))
    bits|=8;
  Free(first);
  Free(wide);
  U8 buf[1024],*rip=pc;
  Bool raw=Raw(FALSE);
  if (PutSrcLink(pc+1,1,buf) && link && StrMatch(link,buf) && StrMatch(expect,buf))
    bits|=16;
  Free(link);
  link=SrcEdLink(pc,1);
  Ui(buf,&rip);
  if (rip>pc && link && StrMatch(link,buf) && StrMatch(name,buf))
    bits|=32;
  Raw(raw);
  if (bits!=63)
    "Body %s %s %s %d\n",name,actual,file,line;
  Free(dest);
  Free(expect);
  Free(actual);
  Free(link);
  Free(file);
  return bits;
}

U0 PrivateMapProbe()
{
  CHashTable *table=Fs->hash_table;
  CHashExport *kernel=HashFind("SYS_KERNEL",table,HTT_EXPORT_SYS_SYM);
  CHashExport *compiler=HashFind("__unholyos_sysv.ExePutS",table,HTT_EXPORT_SYS_SYM);
  private_kpc=PrivateCall("FileRead",15);
  private_cpc=PrivateCall("ExePutS",40);
  I64 k=kernel->use_cnt,c=compiler->use_cnt;
  I64 a=PrivateLocation(private_kpc,"FileReadGuestCpp","/Kernel/BlkDev/DskFile.UCPP");
  I64 b=PrivateLocation(private_cpc,"ExePutSCpp","/Compiler/CMain.UCPP");
  "Private source maps %X %X %d DONE\n",a,b,k==kernel->use_cnt && c==compiler->use_cnt;
}

PrivateMapProbe;
