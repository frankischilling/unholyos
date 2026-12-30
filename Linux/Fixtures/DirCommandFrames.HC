// Terry A. Davis's ADskB.HC releases each search tree through DirTreeDel.
CTask *df_owner;
I64 df_n,df_pc[32][5];

U0 DFFree(U8 *p)
{
  I64 i,j;
  if (Fs!=df_owner || !p) return;
  j=df_n++&31;
  for (i=0;i<5;i++)
    df_pc[j][i]=Caller(i+1);
}

Bool DFSite(I64 j,I64 i,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(df_pc[j][i],&off);
  return h && off>0 && !StrCmp(h->str,name);
}

I64 DFCommand(I64 mode,U8 *name,U8 *file,I64 expect)
{
  I64 i,n=0,bits=0;
  U8 *sp=GetRSP,*m=ext[EXT_HEAPLOG_MALLOC],*f=ext[EXT_HEAPLOG_FREE];
  Bool silent=Silent;
  df_n=0;
  PUSHFD
  CLI
  if (!Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0)) {
    df_owner=Fs;
    ext[EXT_HEAPLOG_MALLOC]=NULL;
    ext[EXT_HEAPLOG_FREE]=&DFFree;
    LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    try {
      switch (mode) {
        case 0: n=Size(file); break;
        case 1: n=FF(file); break;
        case 2: n=Zip(file); break;
        case 3: n=Unzip(file); break;
      }
    } catch {
      Fs->catch_except=TRUE;
      n=-1;
    }
    LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
    ext[EXT_HEAPLOG_MALLOC]=m;
    ext[EXT_HEAPLOG_FREE]=f;
    df_owner=NULL;
  }
  POPFD
  Silent(silent);
  if (sp==GetRSP && n==expect) bits|=1;
  for (i=0;i<32 && i<df_n;i++)
    if (DFSite(i,0,"Free")) {
      if (DFSite(i,1,"DirEntryDel") && DFSite(i,2,"DirTreeDel") &&
          DFSite(i,3,name) && DFSite(i,4,"DFCommand"))
        bits|=2;
      if (DFSite(i,1,name) && DFSite(i,2,"DFCommand"))
        bits|=4;
    }
  return bits;
}

U0 DirCommandFrames()
{
  U8 *file="B:/DFProbe/DFTest.TXT",*zfile="B:/DFProbe/DFTest.TXT.Z",*p;
  I64 bits=0,n;
  if (DirMk("B:/DFProbe") && FileWrite(file,"ABC",3)) {
    bits=DFCommand(0,"Size",file,3);
    bits|=DFCommand(1,"FF",file,1)<<4;
    bits|=DFCommand(2,"Zip",file,1)<<8;
    bits|=DFCommand(3,"Unzip",zfile,1)<<12;
    p=FileRead(file,&n);
    if (p && n==3 && !MemCmp(p,"ABC",3) && !FileFind(zfile)) bits|=0x10000;
    Free(p);
    Del(file,,,FALSE);
    Del("B:/DFProbe",,TRUE,FALSE);
  }
  "Directory releases %X DONE\n",bits;
}

DirCommandFrames;
