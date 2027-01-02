// Exercise the loader in Terry A. Davis's Kernel/KLoad.HC with a private table.
CTask *kr_owner;
I64 kr_n,kr_pc[384][7],kr_size[384];
U8 *kr_ptr[384];

U0 KrAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP;
  if (Fs==kr_owner && kr_n<384) {
    j=kr_n++;
    bp=*bp;
    kr_size[j]=bp[2];
    kr_ptr[j]=p;
    for (i=0;i<7;i++) kr_pc[j][i]=Caller(i+1);
  }
}

U0 KrFree(U8 *p)
{
  I64 i,j;
  if (Fs==kr_owner && kr_n<384) {
    j=kr_n++;
    kr_size[j]=-1;
    kr_ptr[j]=p;
    for (i=0;i<7;i++) kr_pc[j][i]=Caller(i+1);
  }
}

U8 *KrRec(U8 *p,U8 ty,U32 off,U8 *name)
{
  *p++=ty;
  *p(U32 *)=off;
  p+=4;
  StrCpy(p,name);
  return p+StrLen(name)+1;
}

CBinFile *KrBin()
{
  CBinFile *f=CAlloc(512);
  U8 *p=f(U8 *)+128;
  f->module_align_bits=4;
  f->bin_signature=BIN_SIGNATURE_VAL;
  f->org=INVALID_PTR;
  f->patch_table_offset=128;
  p=KrRec(p,IET_IMM_I64,0,"KrLate");
  p=KrRec(p,IET_REL_I32,8,"");
  p=KrRec(p,IET_REL32_EXPORT,72,"KrLate");
  p=KrRec(p,IET_IMM_I64,16,"KrLate");
  p=KrRec(p,IET_ZEROED_CODE_HEAP,1,"KrCode");
  *p(U32 *)=27;
  p+=4;
  *p(U32 *)=32;
  p+=4;
  p=KrRec(p,IET_ZEROED_DATA_HEAP,1,"KrData");
  *p(I64 *)=29;
  p+=8;
  *p(U32 *)=40;
  p+=4;
  *p++=IET_END;
  f->file_size=p-f(U8 *);
  return f;
}

I64 kr_msg,kr_pc2[7];
Bool KrMsg(U8 *s)
{
  I64 i;
  if (kr_owner!=Fs || StrCmp(s,"Unresolved Reference:KrLate\n"))
    return FALSE;
  kr_msg++;
  for (i=0;i<7;i++) kr_pc2[i]=Caller(i);
  return TRUE;
}
Bool KrSite(I64 pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool KrChain(I64 *pc,I64 i,Bool from_import,Bool disk)
{
  if (from_import && !KrSite(pc[i++],"LoadOneImport")) return FALSE;
  if (!KrSite(pc[i++],"LoadPass1")) return FALSE;
  if (disk && !KrSite(pc[i++],"Load")) return FALSE;
  return KrSite(pc[i],"KrWatch");
}

I64 kr_sizes[12]={144,-1,80,7,72,7,27,72,7,29,72,7};

I64 KrWatch(Bool disk)
{
  U0 (*pass)(U8 *,U8 *,I64);
  CBinFile *f=KrBin,*file=NULL;
  U8 *base=f(U8 *)+sizeof(CBinFile),*src=f(U8 *)+128,*olda=ext[EXT_HEAPLOG_MALLOC],
     *oldf=ext[EXT_HEAPLOG_FREE];
  CHashTable *table=HashTableNew(1024),*saved=Fs->hash_table;
  CKeyDevEntry *hook;
  CHashExport *ex;
  I64 j,sp,start,i,bits=0;
  CHashGeneric *module;
  pass=&LoadPass1;
  if (disk) FileWrite("B:/Krt.BIN",f,f->file_size);
  table->next=saved;
  Fs->hash_table=table;
  hook=KeyDevAdd(NULL,&KrMsg,0x10000000);
  kr_n=kr_msg=0;
  kr_owner=Fs;
  sp=GetRSP;
  PUSHFD
  CLI
  ext[EXT_HEAPLOG_MALLOC]=&KrAlloc;
  ext[EXT_HEAPLOG_FREE]=&KrFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  if (disk) file=Load("B:/Krt.BIN");
  else (*pass)(src,base,0);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=olda;
  ext[EXT_HEAPLOG_FREE]=oldf;
  POPFD
  kr_owner=NULL;
  if (sp==GetRSP && (!disk || file)) bits|=1;
  if (disk) base=file(U8 *)+sizeof(CBinFile);
  KeyDevRem(hook);
  if (kr_msg==1 && KrSite(kr_pc2[0],"KrMsg") && KrSite(kr_pc2[1],"PutS") &&
      KrSite(kr_pc2[2],"Print") && KrChain(kr_pc2,3,TRUE,disk)) bits|=2;

  // A disk load frees both names after the two passes finish.
  start=kr_n-12;
  if (disk) start-=2;
  if ((!disk && !start) || (disk && start>=4 && kr_n<384)) {
    for (j=0;j<12;j++)
      if (kr_size[start+j]!=kr_sizes[j]) break;
    if (j==12 && kr_ptr[start]==kr_ptr[start+1]) bits|=4;
    for (j=0;j<12;j++) {
      i=start+j;
      if (j<2) {
        if (!j) {
          if (!KrSite(kr_pc[i][0],"MAlloc") || !KrSite(kr_pc[i][1],"StrPrintJoin") ||
              !KrSite(kr_pc[i][2],"Print") || !KrChain(&kr_pc[i],3,TRUE,disk)) break;
        } else if (!KrSite(kr_pc[i][0],"Free") || !KrSite(kr_pc[i][1],"Print") ||
                   !KrChain(&kr_pc[i],2,TRUE,disk)) break;
      } else {
        if (!KrSite(kr_pc[i][0],"MAlloc") || !KrChain(&kr_pc[i],2,j<4,disk)) break;
        if (kr_sizes[j]==7) {
          if (!KrSite(kr_pc[i][1],"StrNew")) break;
        } else if (!KrSite(kr_pc[i][1],"CAlloc")) break;
      }
    }
    if (j==12) bits|=8;
    if ((!disk || file) && *base(I64 *)==base+72 && base[8](I32)==60 &&
        base[16](I64)==base+72 && base[32](U32)==kr_ptr[start+6](U32) &&
        base[40](I64)==kr_ptr[start+9] && kr_ptr[start+9] && !*kr_ptr[start+9](I64 *)) bits|=16;
    if ((ex=HashSingleTableFind("KrLate",table,HTT_EXPORT_SYS_SYM)) &&
        kr_ptr[start+4]==ex && ex->str==kr_ptr[start+5] && ex->use_cnt==3 &&
        !HashSingleTableFind("KrLate",table,HTT_IMPORT_SYS_SYM)) bits|=32;
    module=HashSingleTableFind("/Krt",table,HTT_MODULE);
    if (disk) {
      if (module && module->user_data0==file && module==kr_ptr[start-2] &&
          KrSite(kr_pc[start-2][2],"HashGenericAdd") &&
          KrSite(kr_pc[start-2][3],"Load") && KrSite(kr_pc[0][1],"ExtDft") &&
          KrSite(kr_pc[0][2],"Load") && kr_ptr[kr_n-1]==kr_ptr[start-3] &&
          KrSite(kr_pc[kr_n-1][0],"Free") && KrSite(kr_pc[kr_n-1][1],"Load") &&
          KrSite(kr_pc[kr_n-2][0],"Free") && KrSite(kr_pc[kr_n-2][1],"Load")) bits|=64;
    } else if (!module) bits|=64;
  }
  if (ex=HashSingleTableFind("KrCode",table,HTT_EXPORT_SYS_SYM)) Free(ex->val);
  if (ex=HashSingleTableFind("KrData",table,HTT_EXPORT_SYS_SYM)) Free(ex->val);
  Fs->hash_table=saved;
  table->next=NULL;
  HashTableDel(table);
  Free(file);
  Free(f);
  return bits;
}

I64 kr_main_pc[4],kr_seen;

U0 KrEntry()
{
  I64 i;
  kr_seen++;
  for (i=0;i<4;i++) kr_main_pc[i]=Caller(i);
}

I64 KrMain()
{
  U0 (*pass)(U8 *,U8 *,I64);
  U8 src[16],*p;
  I64 sp,bits=0;
  pass=&LoadPass2;
  p=KrRec(src,IET_MAIN,0,"");
  *p=IET_END;
  sp=GetRSP;
  kr_seen=0;
  (*pass)(src,&KrEntry,0);
  if (sp==GetRSP) bits|=1;
  if (kr_seen==1) bits|=2;
  if (KrSite(kr_main_pc[0],"KrEntry") && KrSite(kr_main_pc[1],"Call") &&
      KrSite(kr_main_pc[2],"LoadPass2") && KrSite(kr_main_pc[3],"KrMain")) bits|=4;
  return bits;
}

I64 KrReject()
{
  CBinFile *f=CAlloc(128);
  I64 j,sp,tag=0,calls[2],released=0,bits=0;
  U8 *name=NULL,*data=NULL;
  U8 *olda=ext[EXT_HEAPLOG_MALLOC],*oldf=ext[EXT_HEAPLOG_FREE];
  U8 *path="B:/KrBad.BIN";
  f->org=INVALID_PTR;
  f->file_size=128;
  f->patch_table_offset=64;
  FileWrite(path,f,128);
  sp=GetRSP;
  kr_n=0;
  kr_owner=Fs;
  PUSHFD
  CLI
  ext[EXT_HEAPLOG_MALLOC]=&KrAlloc;
  ext[EXT_HEAPLOG_FREE]=&KrFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  try {
    Load(path);
  } catch {
    Fs->catch_except=TRUE;
    tag=Fs->except_ch;
    for (j=0;j<2;j++) calls[j]=Fs->except_callers[j];
  }
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=olda;
  ext[EXT_HEAPLOG_FREE]=oldf;
  POPFD
  kr_owner=NULL;
  if (sp==GetRSP && tag=='BinModul') bits|=1;
  // Exception reporting can allocate on this task. Identify the two buffers
  // returned to Load and check their releases before the exception.
  for (j=0;j<kr_n;j++) {
    if (kr_size[j]>=0) {
      if (KrSite(kr_pc[j][1],"ExtDft") && KrSite(kr_pc[j][2],"Load"))
        name=kr_ptr[j];
      if (KrSite(kr_pc[j][1],"RedSeaFileRead") && KrSite(kr_pc[j][2],"FileRead") &&
          KrSite(kr_pc[j][3],"Load"))
        data=kr_ptr[j];
    } else if (KrSite(kr_pc[j][1],"Load") && KrSite(kr_pc[j][2],"KrReject")) {
      if (!released && data && kr_ptr[j]==data) released=1;
      else if (released==1 && name && kr_ptr[j]==name) released=2;
      else released=-1;
    }
  }
  if (released==2 && kr_n<384) bits|=2;
  if (tag=='BinModul' && KrSite(calls[0],"Load") && KrSite(calls[1],"KrReject"))
    bits|=4;
  Del(path,,,FALSE);
  Free(f);
  return bits;
}

I64 KrNames()
{
  U0 (*one)(U8 **,U8 *,I64),(*pass)(U8 *,U8 *,I64);
  CHashTable *saved=Fs->hash_table,*table=HashTableNew(256);
  CHashExport *ex=CAlloc(sizeof(CHashExport));
  U8 *name=MAlloc(90),buf[80],expected[80],rec[224],*src=rec+1,*end=src,*s=name;
  I64 i,k,x,width,bits=0;
  one=&LoadOneImport;
  pass=&LoadPass1;
  for (i=0;i<89;i++) name[i]=0x80+(i*19)%127;
  name[89]=0;
  ex->type=HTT_EXPORT_SYS_SYM|HTF_IMM;
  ex->str=name;
  ex->val=0xFEDCBA9876543210;
  table->next=saved;
  Fs->hash_table=table;
  HashAdd(ex,table);
  MemSet(expected,0xA5,sizeof(expected));
  for (i=0;i<8;i++) {
    k=1+i*8;
    end=KrRec(end,IET_REL_I8+i,k,s);
    s="";
    width=1<<(i>>1);
    x=ex->val;
    if (!(i&1)) x-=buf+k+width;
    MemCpy(expected+k,&x,width);
  }
  *end=IET_END;
  MemSet(buf,0xA5,sizeof(buf));
  (*pass)(src,buf,LDF_SILENT);
  if (!MemCmp(buf,expected,sizeof(buf))) bits|=1;
  MemSet(buf,0xA5,sizeof(buf));
  (*one)(&src,buf,LDF_SILENT);
  if (src==end && !MemCmp(buf,expected,sizeof(buf))) bits|=2;
  if (ex->use_cnt==2) bits|=4;
  Fs->hash_table=saved;
  table->next=NULL;
  HashTableDel(table);
  return bits;
}

U0 LoadFrames()
{
  CBlkDev *bd;
  I64 raw,disk;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) ||
      Let2Drv('B')->bd->type!=BDT_RAM || FileFind("B:/Krt.BIN") ||
      FileFind("B:/KrBad.BIN")) throw('Probe');
  raw=KrWatch(FALSE);
  disk=KrWatch(TRUE);
  Del("B:/Krt.BIN",,,FALSE);
  "\nLoader frames %X %X %X %X %X DONE\n",raw,disk,KrMain,KrReject,KrNames;
}

LoadFrames;
