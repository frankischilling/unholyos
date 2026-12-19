// Exercise the destructive list walks from Terry A. Davis's DskChk.HC.
CDirEntry *DskChkNode(I64 c,I64 size)
{
  CDirEntry *de=CAlloc(sizeof(CDirEntry));
  de->full_name=StrNew("Check.BIN");
  de->clus=c;
  de->size=size;
  return de;
}

I64 DskChkRedList()
{
  I64 bits=0,map=0x80E,res=0;
  CDrv dv;
  CDirEntry *de;
  MemSet(&dv,0,sizeof(CDrv));
  dv.data_area=64;
  de=DskChkNode(65,512);
  de->attr=RS_ATTR_DIR;
  de->sub=DskChkNode(66,513);
  if (!RedSeaChkDskLst(&dv,de,&bits,&map,11,512) &&
      bits==14 && map==0x800) res|=1;
  de=DskChkNode(66,1);
  de->next=DskChkNode(75,513);
  if (RedSeaChkDskLst(&dv,de,&bits,&map,11,512)==3 &&
      bits==0x80E && !map) res|=2;
  if (!RedSeaChkDskLst(&dv,NULL,&bits,&map,11,512)) res|=4;
  return res;
}

I64 DskChkFatList(CDrv *dv)
{
  I64 bits=0,res=0,bpc=dv->spc*BLK_SIZE;
  U32 map[16];
  CDirEntry *de;
  MemSet(map,0,sizeof(map));
  // FRAG.BIN follows 5, 12, 7 on disk. The caller's table only marks allocation.
  map[5]=map[7]=map[12]=1;
  map[9]=0x12345678;
  de=DskChkNode(0,0);
  de->attr=RS_ATTR_DIR;
  de->sub=DskChkNode(5,2501);
  if (!FAT32ChkDskLst(dv,de,&bits,map,12,bpc) && bits==0x10A0) res|=1;
  if (!map[5] && !map[12] && !map[7] && map[9]==0x12345678) res|=2;
  // Cluster 7 was already seen, but its allocation flag is set again.
  map[7]=1;
  if (FAT32ChkDskLst(dv,DskChkNode(7,bpc),&bits,map,12,bpc)==1 &&
      !map[7]) res|=4;
  bits=0;
  de=DskChkNode(7,bpc+1);
  de->next=DskChkNode(13,1);
  if (FAT32ChkDskLst(dv,de,&bits,map,12,bpc)==4 && bits==128) res|=8;
  map[7]=1;
  bits=0;
  if (FAT32ChkDskLst(dv,DskChkNode(7,0),&bits,map,12,bpc)==1 &&
      !map[7]) res|=16;
  if (!FAT32ChkDskLst(dv,NULL,&bits,map,12,bpc)) res|=32;

  // The live link is a full U32. Its high bits can end the chain.
  U0 (*select)(CDrv *drive,I64 cluster,I64 selector);
  U32 *fat;
  I64 save;
  select=&DrvFATBlkSet;
  (*select)(dv,5,3);
  fat=dv->cur_fat_blk;
  save=fat[5];
  fat[5]=0x1000000C;
  bits=0;
  map[5]=map[12]=1;
  if (!FAT32ChkDskLst(dv,DskChkNode(5,bpc),&bits,map,12,bpc) &&
      bits==32 && !map[5] && map[12]) res|=64;
  fat[5]=save;

  // DskChk.HC changes both maps before ClusNumNext checks the drive.
  de=DskChkNode(7,bpc);
  bits=0;
  map[7]=1;
  try {
    FAT32ChkDskLst(NULL,de,&bits,map,12,bpc);
  } catch {
    if (Fs->except_ch=='Drv' && bits==128 && !map[7]) res|=128;
    Fs->catch_except=TRUE;
    DirEntryDel(de);
  }
  return res;
}

U0 DskChkListProbe()
{
  I64 red,fat=0,drives=0;
  CDrv *dv=Let2Drv('C',FALSE);
  Bool fix=FALSE,confirm=TRUE,old=Silent;
  U8 *save=DirCur,*after;
  red=DskChkRedList;
  if (dv && dv->fs_type==FSt_FAT32) {
    fat=DskChkFatList(dv);
    if (FAT32UnusedDrvSpace('C')==DrvUnused('C')) drives|=1;
    if (!FAT32ChkDsk('C',&fix,&confirm) && !fix && confirm) drives|=2;
  }
  U8 letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  bd->max_blk=511;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1) {
    if (RedSeaUnusedDrvSpace(letter)==DrvUnused(letter)) drives|=4;
    if (!RedSeaChkDsk(letter,&fix,&confirm) && !fix && confirm) drives|=8;
    BlkDevDel(bd);
  }
  after=DirCur;
  if (!StrCmp(save,after)) drives|=16;
  Free(save);
  Free(after);
  Silent(old);
  DocClear(,TRUE);
  "Disk lists %X %X %X DONE\n",red,fat,drives;
}

DskChkListProbe;
