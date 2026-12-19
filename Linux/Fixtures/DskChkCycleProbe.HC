// UnholyOS bounds corrupt chains. The original loop would never return.
// Use the disposable FAT32 test disk and change only its clean cache.
U0 DskChkCycleProbe()
{
  CDrv *dv=Let2Drv('C');
  U0 (*select)(CDrv *drive,I64 cluster,I64 selector);
  U32 *fat,map[16];
  CDirEntry *de;
  I64 bits=0,res=0,save;
  Bool old=Silent;
  select=&DrvFATBlkSet;
  (*select)(dv,5,3);
  fat=dv->cur_fat_blk;
  if (!dv->fat_blk_dirty && fat[5]==12 && fat[12]==7 && fat[7]>=0x0FFFFFF8) {
    save=fat[7];
    fat[7]=12;
    MemSet(map,0,sizeof(map));
    map[5]=map[12]=map[7]=1;
    de=CAlloc(sizeof(CDirEntry));
    de->full_name=StrNew("FRAG.BIN");
    de->clus=5;
    de->size=2501;
    if (FAT32ChkDskLst(dv,de,&bits,map,12,dv->spc*BLK_SIZE)==2) res|=1;
    fat[7]=save;
    if (bits==0x10A0 && !map[5] && !map[12] && !map[7] &&
        !dv->fat_blk_dirty) res|=2;
  }
  Silent(old);
  "Disk cycle %X DONE\n",res;
}

DskChkCycleProbe;
