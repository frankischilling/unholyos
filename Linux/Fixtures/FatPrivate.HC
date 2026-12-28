// Terry A. Davis's Kernel/BlkDev/DskDrv.HC accepts a caller's own CDrv.
Bool FatPrivateCaller(U8 *pc,U8 *name)
{
  I64 offset;
  CHash *sym=FunSegFind(pc,&offset);
  return sym && !StrCmp(sym->str,name);
}

I64 FatPrivateRequests()
{
  CDrv dv;
  U0 (*alloc_cache)(CDrv *),(*clean)(CDrv *,I64),(*select)(CDrv *,I64,I64);
  U8 **p=Fs->except_callers;
  I64 i,c,sel,mode,bits=0,sector,dirty;
  Bool okay;
  alloc_cache=&DrvFATBlkAlloc;
  clean=&DrvFATBlkClean;
  select=&DrvFATBlkSet;
  for (i=0;i<18;i++) {
    MemSet(&dv,0,sizeof(CDrv));
    if (i<11 || i>=15)
      dv.dv_signature=DRV_SIGNATURE_VAL;
    dv.fs_type=FSt_FAT32;
    dv.fat1=1;
    dv.fat2=10;
    dv.data_area=32;
    c=127;
    mode=0;
    sel=3;
    switch (i) {
      case 1: dv.cur_fat_blk_num=1;c=128;break;
      case 2: dv.fs_type=FSt_REDSEA;c=32+4095;break;
      case 3: c=INVALID_CLUS;break;
      case 4: dv.fs_type=0;break;
      case 5: mode=1;break;
      case 6: mode=1;sel=2;dv.fat_blk_dirty=1;break;
      case 7: mode=1;dv.fat_blk_dirty=1;break;
      case 8: c=128;break;
      case 9: dv.fs_type=FSt_REDSEA;c=31;dv.cur_fat_blk_num=-1;break;
      case 10: dv.fs_type=FSt_REDSEA;c=32+4096;dv.cur_fat_blk_num=1;break;
      case 11: mode=1;break;
      case 12: dv.cur_fat_blk_num=0;break;
      case 13: c=128;break;
      case 14: mode=1;dv.fat_blk_dirty=1;sel=4;break;
      case 15: mode=2;dv.cur_fat_blk_num=5;dv.fat_blk_dirty=3;break;
      case 16: dv.cur_fat_blk_num=-1;c=-2;break;
      case 17: dv.fs_type=FSt_REDSEA;dv.cur_fat_blk_num=-1;c=INVALID_CLUS;break;
    }
    sector=dv.cur_fat_blk_num;
    dirty=dv.fat_blk_dirty;
    okay=FALSE;
    try {
      if (!mode) (*select)(&dv,c,sel);
      if (mode==1) (*clean)(&dv,sel);
      if (mode==2) (*alloc_cache)(&dv);
      okay=i!=3 && i!=4 && i!=7 && i!=8 && i!=13 && i!=15 && i!=17;
    } catch {
      Fs->catch_except=TRUE;
      switch (i) {
        case 3: case 4: case 17:
          okay=Fs->except_ch=='Drv' && FatPrivateCaller(p[0],"DrvFATBlkSet");
          break;
        case 13:
          sector=1;
          okay=Fs->except_ch=='Drv' && FatPrivateCaller(p[0],"DrvChk") &&
               FatPrivateCaller(p[1],"BlkRead") && FatPrivateCaller(p[2],"DrvFATBlkSet");
          break;
        case 7: case 8: case 15:
          okay=Fs->except_ch=='BlkDev' && FatPrivateCaller(p[0],"BlkDevChk") &&
               FatPrivateCaller(p[1],"BlkDevLock") && FatPrivateCaller(p[2],"DrvLock");
          if (i==7)
            okay=okay && FatPrivateCaller(p[3],"BlkWrite") &&
                 FatPrivateCaller(p[4],"DrvFATBlkClean");
          else if (i==8) {
            sector=1;
            okay=okay && FatPrivateCaller(p[3],"BlkRead") && FatPrivateCaller(p[4],"DrvFATBlkSet");
          } else {
            sector=dirty=0;
            okay=okay && FatPrivateCaller(p[3],"BlkRead") &&
                 FatPrivateCaller(p[4],"DrvFATBlkAlloc") && dv.cur_fat_blk &&
                 MSize(dv.cur_fat_blk)>=BLK_SIZE;
          }
          break;
      }
    }
    if (okay && dv.cur_fat_blk_num==sector && dv.fat_blk_dirty==dirty &&
        (i==15 || !dv.cur_fat_blk) && !dv.owning_task)
      bits|=1<<i;
    Free(dv.cur_fat_blk);
  }
  return bits;
}

I64 FatPrivateMedia()
{
  CDrv dv;
  CBlkDev bd;
  U0 (*alloc_cache)(CDrv *),(*clean)(CDrv *,I64),(*select)(CDrv *,I64,I64);
  I64 bits=0;
  U32 *data=CAlloc(64*BLK_SIZE),*first=data+128,*second=data+512,*buf;
  MemSet(&dv,0,sizeof(CDrv));
  MemSet(&bd,0,sizeof(CBlkDev));
  dv.dv_signature=DRV_SIGNATURE_VAL;
  dv.bd=&bd;
  dv.fs_type=FSt_FAT32;
  dv.size=64;
  dv.spc=1;
  dv.fat1=1;
  dv.fat2=4;
  dv.data_area=6;
  bd.type=BDT_RAM;
  bd.bd_signature=BD_SIGNATURE_VAL;
  bd.flags=BDF_INITIALIZED;
  bd.first_drv_let=blkdev.boot_drv_let;
  bd.RAM_dsk=data;
  bd.max_blk=63;
  bd.blk_size=BLK_SIZE;
  first[0]=11;
  first[128]=12;
  second[0]=21;
  second[128]=22;
  alloc_cache=&DrvFATBlkAlloc;
  clean=&DrvFATBlkClean;
  select=&DrvFATBlkSet;
  (*alloc_cache)(&dv);
  buf=dv.cur_fat_blk;
  if (buf[0]==11 && !dv.cur_fat_blk_num && !dv.fat_blk_dirty) bits|=1;
  (*select)(&dv,5,1);
  if (buf[0]==11) bits|=2;
  (*select)(&dv,128,1);
  if (buf[0]==22 && dv.cur_fat_blk_num==1) bits|=4;
  buf[0]=45;
  dv.fat_blk_dirty=3;
  (*clean)(&dv,0);
  if (first[128]==45 && second[128]==22 && dv.fat_blk_dirty==3) bits|=8;
  (*clean)(&dv,1);
  if (second[128]==45 && dv.fat_blk_dirty==2) bits|=16;
  buf[0]=47;
  dv.fat_blk_dirty=1;
  (*select)(&dv,1,3);
  if (first[128]==47 && second[128]==47 && !dv.fat_blk_dirty && buf[0]==11) bits|=32;
  dv.fs_type=FSt_REDSEA;
  dv.fat2=dv.fat1;
  buf[0]=49;
  dv.fat_blk_dirty=1;
  (*select)(&dv,dv.data_area+4096,2);
  if (first[0]==49 && buf[0]==47 && !dv.fat_blk_dirty && dv.cur_fat_blk_num==1)
    bits|=64;
  if (!dv.owning_task && !bd.owning_task && !dv.locked_flags && !bd.locked_flags)
    bits|=128;
  Free(buf);
  Free(data);
  return bits;
}

"Private FAT %X %X DONE\n",FatPrivateRequests,FatPrivateMedia;
