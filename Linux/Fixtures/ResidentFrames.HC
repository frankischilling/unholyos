// Trace the resident branches of Terry A. Davis's Kernel/BlkDev/DskFile.HC.
CTask *rf_owner;
U8 *rf_path,*rf_ptr[256];
I64 rf_n,rf_size[256],rf_pc[256][5],rf_nested;

U0 RfAlloc(U8 *p)
{
  I64 i,j,*bp=GetRBP,n;
  U8 *copy;
  if (Fs!=rf_owner || rf_n>=256) return;
  j=rf_n++;
  bp=*bp;
  rf_size[j]=bp[2];
  rf_ptr[j]=p;
  for (i=0;i<5;i++) rf_pc[j][i]=Caller(i+1);
  if (rf_nested==1 && rf_size[j]==54) {
    rf_owner=NULL;
    copy=FileRead(rf_path,&n);
    if (copy && n==53 && copy[0]=='A' && copy[52]=='A' && !copy[53])
      rf_nested=2;
    Free(copy);
    rf_owner=Fs;
  }
}

U0 RfFree(U8 *p)
{
  I64 i,j;
  if (Fs!=rf_owner || rf_n>=256) return;
  j=rf_n++;
  rf_size[j]=-1;
  rf_ptr[j]=p;
  for (i=0;i<5;i++) rf_pc[j][i]=Caller(i+1);
}

Bool RfSite(I64 pc,U8 *name)
{
  I64 off;
  CHash *h=FunSegFind(pc,&off);
  return h && h->str && off>0 && !StrCmp(h->str,name);
}

Bool RfEvent(I64 j,I64 size,U8 *ptr,U8 *a,U8 *b=NULL,U8 *c=NULL)
{
  I64 i=1;
  if (j<0 || j>=rf_n || rf_size[j]!=size || rf_ptr[j]!=ptr) return FALSE;
  if (size<0) {
    if (!RfSite(rf_pc[j][0],"Free")) return FALSE;
  } else if (!RfSite(rf_pc[j][0],"MAlloc")) return FALSE;
  if (!RfSite(rf_pc[j][i++],a)) return FALSE;
  if (b && !RfSite(rf_pc[j][i++],b)) return FALSE;
  if (c && !RfSite(rf_pc[j][i++],c)) return FALSE;
  return RfSite(rf_pc[j][i],"RfWatch");
}

I64 RfWatch(I64 mode)
{
  CHashGeneric *entry=HashFind(rf_path,adam_task->hash_table,HTT_FILE),*old;
  U8 *buf=MAlloc(513),*res=NULL,*data=NULL,*name=NULL,*op="FileWrite";
  U8 *olda=ext[EXT_HEAPLOG_MALLOC],*oldf=ext[EXT_HEAPLOG_FREE];
  I64 i,sp,sz=0,attr=0,c=0,uses=-1,bits=0;
  MemSet(buf,'A'+mode,513);
  if (mode==2 && entry) {
    HashRemDel(entry,adam_task->hash_table);
    entry=NULL;
    op="FileRead";
  }
  old=entry;
  if (entry) {
    data=entry->user_data0;
    name=entry->str;
    uses=entry->use_cnt;
  }
  rf_nested=mode==1;
  rf_n=0;
  rf_owner=Fs;
  sp=GetRSP;
  PUSHFD
  CLI
  ext[EXT_HEAPLOG_MALLOC]=&RfAlloc;
  ext[EXT_HEAPLOG_FREE]=&RfFree;
  LBts(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  if (mode==1 || mode==2)
    res=FileRead(rf_path,&sz,&attr);
  else if (mode==4)
    c=FileWrite(rf_path,buf,57);
  else
    c=FileWrite(rf_path,buf,53+mode,0,RS_ATTR_RESIDENT);
  LBtr(&sys_semas[SEMA_HEAPLOG_ACTIVE],0);
  ext[EXT_HEAPLOG_MALLOC]=olda;
  ext[EXT_HEAPLOG_FREE]=oldf;
  POPFD
  rf_owner=NULL;
  if (sp==GetRSP && rf_n && rf_n<256) bits|=1;
  entry=HashFind(rf_path,adam_task->hash_table,HTT_FILE);
  if (mode==1 || mode==2) {
    if (res && sz==53 && res[0]=='A' && res[52]=='A' && !res[53] &&
        ToBool(attr&RS_ATTR_RESIDENT)==(mode==2)) bits|=2;
  } else if (c) bits|=2;
  switch (mode) {
    case 0:
    case 2:
      if (entry && !old && entry->user_data1==53 && entry->use_cnt==1) {
        bits|=4;
        data=entry->user_data0;
        for (i=0;i<rf_n;i++)
          if (RfEvent(i,MSize(data),data,"MAllocIdent","AMAllocIdent",op) &&
              RfEvent(i+1,sizeof(CHashGeneric),entry,"CAlloc","HashGenericAdd",op) &&
              RfEvent(i+2,StrLen(rf_path)+1,entry->str,"StrNew","HashGenericAdd",op))
            bits|=8;
      }
      break;
    case 1:
      if (entry && entry==old && rf_nested==2 && entry->use_cnt==uses+3 &&
          entry->user_data0==data) bits|=4;
      for (i=0;i<rf_n;i++)
        if (RfEvent(i,54,res,"FileRead")) bits|=8;
      break;
    case 3:
      if (entry && entry==old && entry->str==name && entry->user_data1==56 &&
          entry->use_cnt==uses+2 && *entry->user_data0(U8 *)=='D') {
        bits|=4;
        for (i=0;i<rf_n;i++)
          if (RfEvent(i,-1,data,op) && RfEvent(i+1,MSize(buf),entry->user_data0,
              "MAllocIdent","AMAllocIdent",op)) bits|=8;
      }
      break;
    case 4:
      if (!entry && old) bits|=4;
      for (i=0;i<rf_n;i++)
        if (RfEvent(i,-1,name,"HashDel","HashRemDel",op) &&
            RfEvent(i+1,-1,data,"HashDel","HashRemDel",op) &&
            RfEvent(i+2,-1,old,"HashDel","HashRemDel",op)) bits|=8;
      break;
  }
  Free(res);
  Free(buf);
  return bits;
}

U0 ResidentFrames()
{
  I64 i,letter=DrvNextFreeLet('A'),bits=0;
  U8 *disk=CAlloc(128*BLK_SIZE);
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  bd->max_blk=127;
  bd->RAM_dsk=disk;
  if (Bt(&sys_semas[SEMA_HEAPLOG_ACTIVE],0) ||
      BlkDevAdd(bd,,FALSE,TRUE)!=1) throw('Probe');
  rf_path=MStrPrint("%C:/RfData.DD",letter);
  for (i=0;i<5;i++) bits|=RfWatch(i)<<(i*4);
  Del(rf_path,,,FALSE);
  Free(rf_path);
  BlkDevDel(bd);
  Free(disk);
  "Resident frames %X DONE\n",bits;
}
ResidentFrames;
