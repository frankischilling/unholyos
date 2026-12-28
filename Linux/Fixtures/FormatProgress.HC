// Terry A. Davis's Kernel/BlkDev/DskBlk.HC, DskFmt.HC and both formatters.
// Use a fresh RAM disk and one image inside it. No hardware drive is formatted.
class CFmtWatch
{
  CDrv *dv;
  CTask *owner;
  I64 phase,type,seen,old,first,second,last,wrong;
};

U0 FmtWatch(CFmtWatch *w)
{
  CDrv *dv=w->dv;
  CFile *file=dv->bd->file_dsk;
  if (w->phase) return;
  w->phase=1;
  while (w->phase==1) Yield;
  while (w->phase==2) {
    if (dv->owning_task==w->owner) {
      if (dv->fs_type!=w->type) w->wrong++;
      if (progress1==13 && progress1_max==79 && !StrCmp(progress1_desc,"Old"))
        w->old++;
      if (progress1_max==dv->size && file) {
        if (StrCmp(progress1_desc,"Zeroing")) w->wrong++;
        switch (progress1) {
          case 0: w->seen=1; break;
          case 2048: w->first=file->fblk_num; break;
          case 4096: w->second=file->fblk_num; break;
          case 4097: w->last=file->fblk_num; break;
          default: w->wrong++;
        }
      }
    }
    Yield;
  }
}

Bool FmtCheck(CDrv *dv,I64 mode)
{
  CFmtWatch w;
  CTask *task;
  U0 (*fat)(U8,Bool),(*red)(U8,Bool);
  I64 i,n,let=Drv2Let(dv);
  Bool image=dv->bd->type==BDT_ISO_FILE_WRITE,failed=FALSE;
  fat=&FAT32Fmt;
  red=&RedSeaFmt;
  progress1=13;
  progress1_max=79;
  StrCpy(progress1_desc,"Old");
  MemSet(&w,0,sizeof(CFmtWatch));
  w.dv=dv;
  w.owner=Fs;
  w.type=FSt_REDSEA;
  if (mode==3) w.type=FSt_FAT32;
  task=Spawn(&FmtWatch,&w,"Fmt watch",-1,Fs);
  if (!task) return FALSE;
  for (i=0;!w.phase && i<500;i++) Sleep(1);
  PUSHFD
  CLI
  w.phase=2;
  n=Fs->swap_cnter;
  try {
    switch (mode) {
      case 0: (*red)(let,TRUE); break;
      case 1: (*red)(let,FALSE); break;
      case 2: Fmt(let,FALSE,FALSE,FSt_FAT32); break;
      case 3: (*fat)(let,FALSE); break;
    }
  } catch {
    failed=TRUE;
    Fs->catch_except=TRUE;
  }
  n=Fs->swap_cnter-n;
  w.phase=3;
  POPFD
  DeathWait(&task);
  if (failed || w.wrong || dv->owning_task || dv->bd->owning_task ||
      dv->fs_type!=w.type) return FALSE;
  if (image && mode)
    return !w.old && w.seen && w.first==2136 && w.second==4184 &&
           w.last==4185 && !progress1 && !progress1_max && !*progress1_desc;
  if (!image && n!=3+!!mode*3+2*(mode==2)) return FALSE;
  return w.old && !w.seen && progress1==13 && progress1_max==79 &&
         !StrCmp(progress1_desc,"Old");
}

// An exception skips the two progress resets at the end of BlkWriteZero.
Bool FmtInterrupted(CDrv *dv,I64 mode)
{
  CBlkDev *bd=dv->bd;
  CDrv *prev=Fs->cur_dv;
  I64 let=Drv2Let(dv),err=0,flags=bd->flags,sys=dv->fs_type;
  I64 active=mode<2 || mode==3 || mode>=5 && mode&1;
  Bool okay;
  U0 (*fat)(U8,Bool),(*red)(U8,Bool);
  fat=&FAT32Fmt;
  red=&RedSeaFmt;
  progress1=13;
  progress1_max=79;
  StrCpy(progress1_desc,"Old");
  if (mode>=3) bd->flags|=BDF_READ_ONLY;
  try {
    switch (mode) {
      case 0: BlkWriteZero(dv,dv->drv_offset+2049,2049); break;
      case 1: BlkWriteZero(dv,dv->drv_offset+2050,2049); break;
      case 2: BlkWriteZero(dv,dv->drv_offset+4050,2048); break;
      case 3: BlkWriteZero(dv,dv->drv_offset+1024,2049); break;
      case 4: case 5: (*fat)(let,!(mode&1)); break;
      case 6: case 7: (*red)(let,!(mode&1)); break;
      case 8: case 9: Fmt(let,!(mode&1),FALSE,FSt_FAT32); break;
    }
  } catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags=flags;
  okay=!dv->owning_task && !bd->owning_task &&
       (Fs->cur_dv==dv)==(mode>=8) && bd->file_dsk->fblk_num==4185;
  if (mode<3) okay=okay && err=='Drv';
  else okay=okay && err=='BlkDev';
  if (mode==4 || mode==5) okay=okay && dv->fs_type==FSt_FAT32;
  else okay=okay && dv->fs_type==FSt_REDSEA;
  dv->fs_type=sys;
  if (Fs->cur_dv!=prev) Drv(Drv2Let(prev));
  if (active)
    return okay && progress1==2048*(!mode) && !StrCmp(progress1_desc,"Zeroing") &&
           progress1_max==2049+2048*(mode>=5);
  return okay && progress1==13 && progress1_max==79 && !StrCmp(progress1_desc,"Old");
}

I64 FormatProgress()
{
  I64 letter=DrvNextFreeLet('A'),q=DrvNextFreeLet('Q'),bits=0,i,n;
  U8 *saved=DirCur,*ram,*data,*read,*prefix,name[STR_LEN],buf[777];
  CBlkDev *bd,*a;
  CDrv *base,*dv;
  CProgress old;
  U0 (*init_cache)(I64);
  Bool temporary=!blkdev.cache_base,silent=Silent;
  MemCpy(&old,&progress1,sizeof(CProgress));
  init_cache=&DskCacheInit;
  if (temporary) (*init_cache)(0x400000);
  if (!('A'<=letter<='B') || !('Q'<=q<='S')) goto done;
  bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  bd->max_blk=8191;
  bd->RAM_dsk=ram=CAlloc(8192*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    base=Fs->cur_dv;
    if (base->bd==bd && bd->type==BDT_RAM && bd->RAM_dsk==ram &&
        base->fs_type==FSt_REDSEA && base->size==8192) {
      a=BlkDevNextFreeSlot(q,BDT_ISO_FILE_WRITE);
      StrPrint(name,"%C:/PF.ISO.C",letter);
      a->file_dsk_name=StrNew(name);
      a->drv_offset=88;
      a->max_blk=4184;
      a->init_root_dir_blks=2;
      if (BlkDevAdd(a,,TRUE,TRUE)==1) {
        dv=Let2Drv(q);
        if (dv && dv->bd==a && a->type==BDT_ISO_FILE_WRITE &&
            a->file_dsk->dv==base && dv->size==4097 && dv->drv_offset==88) {
          if (a->file_dsk->fblk_num==93 && dv->root_clus==91) bits|=1;
          a->file_dsk->fblk_num=33;
          RedSeaISO9660(name,q);
          if (a->file_dsk->fblk_num==33) bits|=2;
          prefix=ram+a->file_dsk->de.clus*BLK_SIZE;
          data=prefix+88*BLK_SIZE;
          prefix[7]=0xAC;
          data[2049*BLK_SIZE-1]=0x67;
          data[4097*BLK_SIZE-1]=0x55;
          if (FmtInterrupted(dv,0) && data[2049*BLK_SIZE-1]==0x67 &&
              !data[4097*BLK_SIZE-1]) bits|=8192;
          read=MAlloc(4097*BLK_SIZE);
          MemCpy(read,data,4097*BLK_SIZE);
          for (i=1;i<10;i++) if (FmtInterrupted(dv,i)) bits|=8192<<i;
          if (!MemCmp(read,data,4097*BLK_SIZE)) bits|=0x800000;
          Free(read);
          data[4097*BLK_SIZE-1]=0x55;
          if (FmtCheck(dv,0) && data[4097*BLK_SIZE-1]==0x55) bits|=4;
          if (FmtCheck(dv,1) && !data[4097*BLK_SIZE-1]) bits|=8;
          if (FmtCheck(dv,2) && Fs->cur_dv==dv && prefix[7]==0xAC) bits|=16;
          if (FmtCheck(dv,3) && dv->root_clus==2 && dv->fat1==120 &&
              dv->fat2==153 && dv->fis && dv->fis->most_recently_alloced==2 &&
              !MemCmp(data+32*BLK_SIZE,data+65*BLK_SIZE,33*BLK_SIZE)) bits|=32;
          if (dv->fs_type==FSt_FAT32 && Drv(q)) {
            for (i=0;i<sizeof(buf);i++) buf[i]=37*i+(i>>2);
            if (DirMk("DIR") && FileWrite("DIR/PAY.BIN",buf,sizeof(buf))) {
              read=FileRead("DIR/PAY.BIN",&n);
              if (read && n==sizeof(buf) && !MemCmp(buf,read,n)) bits|=64;
              Free(read);
              if (Del("DIR/PAY.BIN")==1 && !FileFind("DIR/PAY.BIN")) bits|=128;
            }
          }
          a->flags&=~BDF_READ_CACHE;
          if (FmtCheck(dv,0) && a->file_dsk->fblk_num==90 && prefix[7]==0xAC)
            bits|=256;
          Drv(letter);
        }
        Unmount(q);
      }
      if (!Let2Drv(q,FALSE) && Fs->cur_dv==base)
        for (i=0;i<4;i++) if (FmtCheck(base,i)) bits|=512<<i;
    }
    Cd(saved);
    BlkDevDel(bd);
  }
  Free(ram);
done:
  if (temporary) (*init_cache)(0);
  MemCpy(&progress1,&old,sizeof(CProgress));
  Silent(silent);
  Free(saved);
  return bits;
}

"Format progress %X DONE\n",FormatProgress;
