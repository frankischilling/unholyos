// BlkRead and DskCacheInvalidate can be the first access after ATAMount.
// Use a 128-block read limit so the complete 264-block window fits on both DVDs.
Bool OpticalFrame(U8 *pc,U8 *name)
{
  I64 offset;
  CHash *sym=FunSegFind(pc,&offset);
  return sym && offset>0 && !StrCmp(sym->str,name);
}

I64 OpticalFirstRead(I64 mode)
{
  CBlkDev *master=Let2BlkDev('T'),*bd;
  CDrv *dv;
  U8 buf[DVD_BLK_SIZE],raw[DVD_BLK_SIZE];
  U0 (*window)(CBlkDev *,U8 *,I64,I64);
  I64 bits=0,size=blkdev.cache_size,reads,err=0,r=0;
  window=&ATAPIReadBlks;
  if (Let2Drv('Z',FALSE) || master->type!=BDT_ATAPI) return 0;
  bd=ATAMount('Z',BDT_ATAPI,master->base0,master->base1,master->unit);
  if (!bd) return 0;
  dv=Let2Drv('Z');
  if (mode&1) bd->flags&=~BDF_READ_CACHE;
  if (mode&2) bd->flags|=BDF_READ_ONLY_OVERRIDE;
  MemSet(buf,0,sizeof(buf));
  PUSHFD
  CLI
  blkdev.cache_size=0x40000;
  reads=blkdev.read_cnt;
  try {
    if (mode<4) {
      r=BlkRead(dv,buf,64,4);
      MemSet(raw,0,sizeof(raw));
      (*window)(bd,raw,64,4);
    } else
      DskCacheInvalidate(dv);
  } catch {
    err=Fs->except_ch;
    if (!OpticalFrame(Fs->except_callers[0],"BlkRead") ||
        !OpticalFrame(Fs->except_callers[1],"OpticalFirstRead")) err=-1;
    Fs->catch_except=TRUE;
  }
  reads=blkdev.read_cnt-reads;
  blkdev.cache_size=size;
  POPFD
  if (bd->max_reads==128 && bd->max_writes==0xFFFF*4 &&
      (bd->flags&(BDF_INITIALIZED|BDF_INIT_IN_PROGRESS))==BDF_INITIALIZED)
    bits|=1;
  if (!master->owning_task && !dv->owning_task && !bd->owning_task) bits|=2;
  if (!mode || mode==4 || mode==5) {
    if (dv->fs_type==FSt_REDSEA && dv->drv_offset==88 && dv->root_clus>0) bits|=4;
    if (reads>=16 && ((!mode && err=='Drv') || mode && !err)) bits|=8;
  } else {
    if (dv->fs_type==FSt_ISO9660 && !dv->drv_offset && !dv->root_clus &&
        dv->size==bd->max_blk+1 && !err) bits|=4;
    if (mode<4) {
      if (r && reads==528 && !MemCmp(buf+1,"CD001",5) &&
          !MemCmp(buf,raw,DVD_BLK_SIZE)) bits|=8;
    } else if (!reads) bits|=8;
  }
  bd->flags&=~BDF_READ_ONLY_OVERRIDE;
  BlkDevDel(bd);
  return bits;
}

// A negative block on a read-only DVD must fail before the data transfer.
Bool OpticalWriteError()
{
  CDrv *dv=Let2Drv('T');
  U8 buf[DVD_BLK_SIZE];
  Bool caught=FALSE;
  if (!(dv->bd->flags&BDF_READ_ONLY) || dv->bd->flags&BDF_READ_ONLY_OVERRIDE)
    return FALSE;
  try BlkWrite(dv,buf,-4,4);
  catch {
    Fs->catch_except=TRUE;
    caught=Fs->except_ch=='BlkDev' &&
           OpticalFrame(Fs->except_callers[0],"BlkWrite") &&
           OpticalFrame(Fs->except_callers[1],"OpticalWriteError");
  }
  return caught && !dv->owning_task && !dv->bd->owning_task;
}

Bool OpticalLookup(I64 mode)
{
  U8 **p=Fs->except_callers;
  CDrv dv,*saved=blkdev.let_to_drv['Z'-'A'];
  CBlkDev bd;
  Bool (*init)(CBlkDev *);
  Bool okay=FALSE;
  init=&BlkDevInit;
  MemCpy(&dv,Let2Drv('T'),sizeof(CDrv));
  MemCpy(&bd,dv.bd,sizeof(CBlkDev));
  dv.bd=&bd;
  bd.first_drv_let='Z';
  bd.bd_signature=0;
  PUSHFD
  CLI
  blkdev.let_to_drv['Z'-'A']=NULL;
  if (mode>=5) DrvMap('Z',&dv);
  try {
    switch (mode) {
      case 0: Let2Drv('?'); break;
      case 1: Let2Drv('z'); break;
      case 2: (*init)(&bd); break;
      case 3: DrvIsWritable('Z',TRUE); break;
      case 4: DrvIsWritable('T',TRUE); break;
      case 5: Let2BlkDev('Z'); break;
      case 6: DrvIsWritable('Z',TRUE); break;
    }
  } catch {
    Fs->catch_except=TRUE;
    if (mode<5) okay=Fs->except_ch=='Drv';
    else okay=Fs->except_ch=='BlkDev';
    if (mode==1 || mode==2 || mode==3) okay=okay && OpticalFrame(*p++,"DrvChk");
    if (mode<4) okay=okay && OpticalFrame(*p++,"Let2Drv");
    if (mode==2) okay=okay && OpticalFrame(*p++,"BlkDevInit");
    if (mode>=5) okay=okay && OpticalFrame(*p++,"BlkDevChk");
    if (mode==3 || mode>=5) okay=okay && OpticalFrame(*p++,"Let2BlkDev");
    if (mode==3 || mode==4 || mode==6) okay=okay && OpticalFrame(*p++,"DrvIsWritable");
    okay=okay && OpticalFrame(*p,"OpticalLookup");
  }
  blkdev.let_to_drv['Z'-'A']=saved;
  POPFD
  return okay;
}

U0 OpticalBlocks()
{
  I64 i,res=0,frames=0;
  for (i=0;i<8;i++) res|=OpticalFirstRead(i)<<(4*i);
  if (OpticalWriteError) frames|=128;
  for (i=0;i<7;i++) if (OpticalLookup(i)) Bts(&frames,i);
  "Optical blocks %X %X DONE\n",res,frames;
}
OpticalBlocks;
