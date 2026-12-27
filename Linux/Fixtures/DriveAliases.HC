// DrvMap changes the letter table. DrvChk validates the record on lookup.
// DrvEnable changes just the disable bit, even on a dirty drive.
I64 DriveAliases()
{
  U8 *name="B:/AliasProbe.DD",*data,*payload=CAlloc(BLK_SIZE);
  CDrv *ram=Let2Drv('B',FALSE),*copy=CAlloc(sizeof(CDrv));
  CDrv *saved=blkdev.let_to_drv['S'-'A'];
  CBlkDev *bd;
  CHash *entry;
  I64 bits=0,n;
  if (!ram) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=255;
    BlkDevAdd(bd,,FALSE,TRUE);
    ram=Let2Drv('B');
  }
  if (Let2Drv('S',FALSE) || !copy || !payload) goto done;
  if (DrvMap('s',copy) && copy->drv_let=='S' &&
      blkdev.let_to_drv['S'-'A']==copy && !Let2Drv('S',FALSE)) bits|=1;
  if (!DrvEnable('S',TRUE) && !DrvMap('?',copy) && copy->drv_let=='S') bits|=2;
  MemCpy(copy,ram,sizeof(CDrv));
  if (DrvMap('S',copy) && Let2Drv('s',FALSE)==copy &&
      Drv2Let(copy)=='S' && Let2Drv('B')==ram && Drv2Let(ram)=='B') bits|=4;
  if (Let2Drv('S',FALSE)!=copy) goto restore;
  copy->locked_flags=1;
  copy->owning_task=NULL;
  copy->fat_blk_dirty=3;
  if (DrvEnable('s',FALSE) && !DrvEnable('S',FALSE) &&
      copy->fs_type==(FSt_REDSEA|1<<FStf_DISABLE)) bits|=8;
  if (copy->fat_blk_dirty==3 && copy->locked_flags==1 && !copy->owning_task &&
      copy->cur_fat_blk==ram->cur_fat_blk && ram->fs_type==FSt_REDSEA) bits|=16;
  if (!DrvEnable('S',TRUE) && DrvEnable('S',TRUE) && copy->fs_type==FSt_REDSEA)
    bits|=32;
  if (DrvMap('b',copy) && Drv2Let(Let2Drv('S'))=='B' &&
      Let2Drv('B')==copy && DrvMap('B',ram)) bits|=64;
  if (DrvMap('S',copy) && Let2Drv('S')==copy && Let2Drv('B')==ram) bits|=128;
restore:
  blkdev.let_to_drv['S'-'A']=saved;
  blkdev.let_to_drv['B'-'A']=ram;
  StrCpy(payload,"hello");
  if (!FileWrite(name,payload,5,0,RS_ATTR_RESIDENT)) goto done;
  entry=HashFind(name,adam_task->hash_table,HTT_FILE);
  if (entry && DrvEnable('B',FALSE) && !DrvEnable('B',FALSE) &&
      entry==HashFind(name,adam_task->hash_table,HTT_FILE)) bits|=256;
  if (bits&256) {
    data=FileRead(name,&n);
    if (data && n==5 && !StrCmp(data,"hello")) bits|=512;
    Free(data);
  }
  if (!DrvEnable('B',TRUE) && entry==HashFind(name,adam_task->hash_table,HTT_FILE))
    bits|=1024;
  MemCpy(copy,ram,sizeof(CDrv));
  if (DrvMap('b',copy) && entry==HashFind(name,adam_task->hash_table,HTT_FILE))
    bits|=2048;
  if (DrvMap('B',ram) && entry==HashFind(name,adam_task->hash_table,HTT_FILE))
    bits|=4096;
  StrCpy(payload,"world");
  if (FileWrite(name,payload,5) && !HashFind(name,adam_task->hash_table,HTT_FILE))
    bits|=8192;
  Del(name,,,FALSE);
done:
  Free(payload);
  Free(copy);
  return bits;
}

"Drive aliases %X DONE\n",DriveAliases;
