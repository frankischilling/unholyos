// Error output from Terry A. Davis's DskChk.HC, MemRep.HC and Kernel/BlkDev.
extern Bool ISOInit(CDrv *dv,I64 blk);
CTask *disk_trace_owner;
I64 disk_trace_n=0,disk_trace_red=0,disk_trace_fat=0;
U64 disk_trace_sum=1;
Bool disk_trace_iso=FALSE,disk_trace_failed=FALSE;

Bool DiskTraceText(U8 *s)
{
  if (Fs!=disk_trace_owner) return FALSE;
  if (StrMatch("ERROR:",s) || StrMatch("WARNING:",s)) {
    // Include all four callers, the color commands and the trailing newline.
    disk_trace_n++;
    while (*s)
      disk_trace_sum=disk_trace_sum*131^*s++;
  }
  return TRUE;
}

CDirEntry *DiskTraceNode(I64 c,I64 size,CDirEntry *sub=NULL)
{
  CDirEntry *de=CAlloc(sizeof(CDirEntry));
  de->full_name=StrNew("Probe");
  de->clus=c;
  de->size=size;
  if (sub) {
    de->attr=RS_ATTR_DIR;
    de->sub=sub;
  }
  return de;
}

I64 DiskTraceScan(CDrv *dv,Bool fat)
{
  I64 i,res=0,c=ClusAlloc(dv,,1,TRUE),bits=0,map=0;
  I64 bpc=dv->spc*BLK_SIZE;
  CDirEntry *de;
  U32 *table;
  U8 *seen;
  Bool fix=FALSE,confirm=TRUE;
  I64 letter=Drv2Let(dv);
  if (c<=0 || c>1023) return 0;
  if (fat) {
    RedSeaFreeClus(dv,c,1);
    RedSeaFreeClus(dv,c,0);
  } else
    FAT32FreeClus(dv,c);

  if (DskChk(letter)==1) res|=1;
  if (fat) {
    if (FAT32ChkDsk(letter,&fix,&confirm)==1) res|=2;
    table=CAlloc(1024*4);
    de=DiskTraceNode(c,0);
    de->next=DiskTraceNode(0,0,DiskTraceNode(c,bpc+1));
    de->next->next=DiskTraceNode(1024,1);
    table[c]=1;
    seen=CAlloc(1024/8);
    i=FAT32ChkDskLst(dv,de,seen,table,1023,bpc);
    if (i==6 && Bt(seen,c) && !table[c]) res|=4;
    Free(seen);Free(table);
  } else {
    if (RedSeaChkDsk(letter,&fix,&confirm)==1) res|=2;
    i=dv->data_area;
    bits=2;
    de=DiskTraceNode(i+1,bpc);
    de->next=DiskTraceNode(i,0,DiskTraceNode(i+16,1));
    de->next->next=DiskTraceNode(i,0,DiskTraceNode(i,0,DiskTraceNode(i+17,1)));
    de->next->next->next=DiskTraceNode(i,0,DiskTraceNode(i,0,
                          DiskTraceNode(i,0,DiskTraceNode(i+18,1))));
    if (RedSeaChkDskLst(dv,de,&bits,&map,15,bpc)==5 && bits==2 && !map)
      res|=4;
  }
  if (DskChk(letter,TRUE,FALSE)==1 && !DskChk(letter)) res|=8;
  return res;
}

U0 DiskTraceRaw(CDrv *dv)
{
  I64 old=dv->fs_type;
  CDirEntry de;
  MemSet(&de,0,sizeof(CDirEntry));
  if (dv!=Fs->cur_dv || dv->bd->type!=BDT_RAM) return;
  // All operations below use the throwaway RAM disk.
  dv->fs_type=0;
  try {
    DirNew(dv,"/",&de);
    FilesFind("*");
    FileFind("Probe");
    FilesFind("Probe",FUF_SINGLE);
    Del("Probe");
  } catch {
    Fs->catch_except=TRUE;
    disk_trace_failed=TRUE;
  }
  dv->fs_type=old;
}

U0 DiskTraceBad(CDrv *dv,U8 letter)
{
  I64 old=dv->fs_type;
  dv->fs_type=0;
  try {
    DskChk(letter);
    DrvView(letter);
    DrvUnused(letter);
    // The storage disc enters before Adam loads the memory reports.
#ifdef DISK_TRACE_MEM
    I64 (*sizes)();
    Bool (*task)(CTask *t,Bool force);
    CHashFun *f=HashFind("BlkDevsSize",adam_task->hash_table,HTT_FUN);
    if (!f) throw('Trace');
    sizes=f->exe_addr;
    f=HashFind("MemRepTask",adam_task->hash_table,HTT_FUN);
    if (!f) throw('Trace');
    task=f->exe_addr;
    (*sizes)();
    (*task)(adam_task,FALSE);
    MemRep;
#endif
  } catch {
    Fs->catch_except=TRUE;
    disk_trace_failed=TRUE;
  }
  dv->fs_type=old;
}

U0 DiskTraceISO(CDrv *dv)
{
  try ISOInit(dv,0);
  catch {
    Fs->catch_except=TRUE;
    disk_trace_iso=Fs->except_ch=='Drv';
  }
}

U0 DiskTraceDrive(U8 letter,U8 *saved)
{
  CDrv *dv=Fs->cur_dv;
  I64 red=0,fat=0;
  U0 (*fmt)(U8,Bool);
  fmt=&FAT32Fmt;
  red=DiskTraceScan(dv,FALSE);
  (*fmt)(letter,TRUE);
  if (dv->fs_type==FSt_FAT32)
    fat=DiskTraceScan(dv,TRUE);
  DiskTraceRaw(dv);
  if (Cd(saved) && Fs->cur_dv!=dv) {
    DiskTraceBad(dv,letter);
    DiskTraceISO(dv);
  }
  disk_trace_red=red;
  disk_trace_fat=fat;
}

U0 DiskTraceRun()
{
  I64 letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CKeyDevEntry *hook;
  Bool raw;
  U8 *saved=DirCur,*ram;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) &&
      Fs->cur_dv->bd==bd && bd->type==BDT_RAM) {
    raw=Raw(ON);
    disk_trace_owner=Fs;
    hook=KeyDevAdd(NULL,&DiskTraceText,0x20000000);
    try DiskTraceDrive(letter,saved);
    catch {
      Fs->catch_except=TRUE;
      disk_trace_failed=TRUE;
    }
    KeyDevRem(hook);
    disk_trace_owner=NULL;
    Raw(raw);
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  "Disk callers %X %X %d %d %d %X DONE\n",disk_trace_red,disk_trace_fat,
        disk_trace_iso,disk_trace_failed,disk_trace_n,disk_trace_sum;
}
DiskTraceRun;
