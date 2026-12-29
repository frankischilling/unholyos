// Terry A. Davis's DskDrv.HC transfers each FAT copy through BlkRead
// or BlkWrite. Exercise both locks and leave the disk bytes unchanged.
I64 fat_callers,fat_state;

Bool FatDrivePC(U8 *pc,U8 *name)
{
  I64 offset;
  CHash *h=FunSegFind(pc,&offset);
  return h && offset>0 && !StrCmp(h->str,name);
}

Bool FatDriveStack(I64 mode)
{
  U8 **p=Fs->except_callers;
  if (mode>=28) {
    if (!FatDrivePC(*p++,"DrvChk")) return FALSE;
  } else if (mode>=24) {
    if (!FatDrivePC(*p++,"BlkDevChk") || !FatDrivePC(*p++,"BlkDevLock") ||
        !FatDrivePC(*p++,"DrvLock")) return FALSE;
  }
  if (mode==6 || mode==7 || 18<=mode<=19 || mode>=20 && mode&2) {
    if (!FatDrivePC(*p++,"BlkRead") || !FatDrivePC(*p++,"DrvFATBlkSet"))
      return FALSE;
  } else if (mode==12 || mode==13) {
    if (!FatDrivePC(*p++,"BlkRead") || !FatDrivePC(*p++,"DrvFATBlkAlloc"))
      return FALSE;
  } else {
    if (!FatDrivePC(*p++,"BlkWrite") || !FatDrivePC(*p++,"DrvFATBlkClean"))
      return FALSE;
    if ((2<=mode<=5 || 14<=mode<=17) && !FatDrivePC(*p++,"DrvFATBlkSet"))
      return FALSE;
    if ((4<=mode<=5 || 14<=mode<=17) && !FatDrivePC(*p++,"ClusNumNext"))
      return FALSE;
    if (14<=mode<=15 && !FatDrivePC(*p++,"FBlkRead")) return FALSE;
    if (16<=mode<=17 && !FatDrivePC(*p++,"ClusBlkRead")) return FALSE;
  }
  return FatDrivePC(*p++,"FatIssue") && FatDrivePC(*p,"FatDriveCalls");
}

U0 FatIssue(CDrv *dv,I64 mode)
{
  CBlkDev *bd=dv->bd;
  CDoc *doc;
  I64 error=0,n,swaps,flags=bd->flags,size=dv->size,c=128;
  I64 expect='Drv',idx=0,dirty=3,yields=2;
  I64 dev_sig=bd->bd_signature,drv_sig=dv->dv_signature;
  CFile f;
  U8 buf[BLK_SIZE];
  U0 (*alloc_cache)(CDrv *),(*clean)(CDrv *,I64),(*select)(CDrv *,I64,I64);
  Bool restore=FALSE,hold=mode&1;
  alloc_cache=&DrvFATBlkAlloc;
  clean=&DrvFATBlkClean;
  select=&DrvFATBlkSet;
  if (dv->fs_type==FSt_REDSEA)
    c=dv->data_area+4096;
  (*alloc_cache)(dv);
  if (Fs==adam_task && (doc=DocPut))
    restore=!LBts(&doc->flags,DOCf_DONT_SWAP_OUT);
  if (hold) DrvLock(dv);
  dv->fat_blk_dirty=3;
  if (mode<6 || 14<=mode<=17) {
    expect='BlkDev';
    bd->flags|=BDF_READ_ONLY;
    MemSet(&f,0,sizeof(CFile));
    f.clus_buf=buf;
    f.clus=f.file_clus_num=INVALID_CLUS;
    f.dv=dv;
    f.de.clus=c;
    f.max_blk=1;
  } else if (mode>=20) {
    if (mode&2) {
      idx=1;
      dirty=dv->fat_blk_dirty=2;
    }
    if (mode>=24) {
      yields=0;
      if (mode>=28) dv->dv_signature=0;
      else {
        expect='BlkDev';
        bd->bd_signature=0;
      }
    } else dv->size=0;
  } else {
    dv->size=dv->fat1-dv->drv_offset;
    if (mode==6 || mode==7) {
      idx=1;
      dirty=dv->fat_blk_dirty=2;
      dv->size++;
    } else if (mode==10 || mode==11) {
      dv->size=dv->fat2-dv->drv_offset;
      yields=4;
    } else if (mode==12 || mode==13) {
      dv->cur_fat_blk_num=1;
      dirty=0;
    } else if (mode==18 || mode==19) {
      idx=1;
      dirty=2;
      yields=4;
      dv->size=dv->fat2+1-dv->drv_offset;
    }
  }
  if (hold) yields=0;
  if (Fs!=adam_task && !IsSingleUser) yields++;
  PUSHFD
  CLI
  n=Fs->swap_cnter;
  try {
    switch (mode) {
      case 0: case 1: case 8: case 9: case 10: case 11:
      case 20: case 21: case 24: case 25: case 28: case 29:
        (*clean)(dv,3); break;
      case 2: case 3: case 6: case 7:
      case 22: case 23: case 26: case 27: case 30: case 31:
        (*select)(dv,c,3); break;
      case 4: case 5:
        ClusNumNext(dv,c); break;
      case 12: case 13:
        (*alloc_cache)(dv); break;
      case 14: case 15: FBlkRead(&f,buf,1); break;
      case 16: case 17: ClusBlkRead(dv,buf,c,1); break;
      case 18: case 19: (*select)(dv,c,1); break;
    }
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  swaps=Fs->swap_cnter-n;
  POPFD
  dv->dv_signature=drv_sig;
  bd->bd_signature=dev_sig;
  dv->size=size;
  bd->flags=flags;
  if (restore) LBtr(&doc->flags,DOCf_DONT_SWAP_OUT);
  if (error==expect && FatDriveStack(mode)) Bts(&fat_callers,mode);
  if (error==expect && swaps==yields && dv->cur_fat_blk_num==idx &&
      dv->fat_blk_dirty==dirty && dv->cur_fat_blk &&
      (!hold && !dv->owning_task && !bd->owning_task ||
       hold && dv->owning_task==Fs && bd->owning_task==Fs)) Bts(&fat_state,mode);
  dv->fat_blk_dirty=0;
  if (hold) DrvUnlock(dv);
}

U0 FatDriveCalls()
{
  I64 j,i,red_state=0,red_callers=0,letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDrv *dv;
  U0 (*fmt)(U8,Bool);
  U8 *saved=DirCur,*ram;
  fmt=&FAT32Fmt;
  bd->max_blk=8191;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    ram=bd->RAM_dsk;
    for (j=0;j<2;j++) {
      if (j) (*fmt)(letter,TRUE);
      dv=Fs->cur_dv;
      fat_callers=fat_state=0;
      if (dv->bd==bd && dv->spc==1)
        for (i=0;i<32;i++)
          if (j || i<4 || 6<=i<=9 || 12<=i<=13 || i>=18)
            FatIssue(dv,i);
      if (!j) {
        red_state=fat_state;
        red_callers=fat_callers;
      }
    }
    "FAT calls %X %X %X %X DONE\n",red_state,red_callers,fat_state,fat_callers;
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
}
FatDriveCalls;
