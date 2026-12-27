// Exercise the IDE paths in Terry A. Davis's DskBlkDev.HC and DskDrv.HC.
// All Z: mounts refer to the same read-only virtual DVD as T:.
CTask *optical_owner;
U8 optical_error[2][256];
I64 optical_count;

Bool OpticalMessage(U8 *s)
{
  if (Fs!=optical_owner) return FALSE;
  if (StrMatch("ERROR:",s)) {
    if (optical_count<2 && StrLen(s)<256)
      StrCpy(optical_error[optical_count],s);
    optical_count++;
  }
  return TRUE;
}

Bool OpticalCallers(I64 n,U8 *callers)
{
  U8 *s=MStrPrint("%s%sFile System Not Supported\n",callers,ST_ERR_ST);
  Bool same=!StrCmp(optical_error[n],s);
  Free(s);
  return same;
}

I64 OpticalSelect()
{
  I64 bits=0;
  CDirContext *ctx;
  CDrv *dv=Let2Drv('Z');
  optical_count=0;
  if (!Drv('Z') && Fs->cur_dv==dv && !StrCmp(Fs->cur_dir,"/")) bits|=1;
  if (optical_count==2 &&
      OpticalCallers(0,"&Drv &DskChg &Drv &OpticalSelect ") &&
      OpticalCallers(1,"&Drv &OpticalSelect &OpticalCheck &OpticalSetup ")) bits|=2;
  optical_count=0;
  DskChg('Z');
  if (optical_count==1 &&
      OpticalCallers(0,"&Drv &DskChg &OpticalSelect &OpticalCheck ")) bits|=4;
  Drv('T');
  optical_count=0;
  if (!Cd("Z:/") && optical_count==1 &&
      OpticalCallers(0,"&Drv &Cd &OpticalSelect &OpticalCheck ")) bits|=8;
  Drv('T');
  optical_count=0;
  ctx=DirContextNew("Z:/Test.HC");
  if (!ctx && optical_count==1 &&
      OpticalCallers(0,"&Drv &DirContextNew &OpticalSelect &OpticalCheck ")) bits|=16;
  DirContextDel(ctx);
  return bits;
}

I64 OpticalCheck()
{
  CBlkDev *master=Let2BlkDev('T'),*bd;
  I64 bits=0;
  if (Let2Drv('Z',FALSE) || master->type!=BDT_ATAPI) return 0;
  bd=ATAMount('Z',BDT_ATAPI,master->base0,master->base1,master->unit);
  if (bd) {
    bd->flags|=BDF_READ_ONLY_OVERRIDE;
    bits=OpticalSelect;
    bd->flags&=~BDF_READ_ONLY_OVERRIDE;
    Drv('T');
    BlkDevDel(bd);
  }
  return bits;
}

I64 OpticalFields()
{
  CBlkDev test,*master=Let2BlkDev('T');
  Bool (*init)(CBlkDev *);
  I64 bits=0,err=0;
  init=&BlkDevInit;
  if (Let2Drv('Z',FALSE)) return 0;
  MemCpy(&test,master,sizeof(CBlkDev));
  test.first_drv_let='Z';
  test.flags|=BDF_INITIALIZED;
  try (*init)(&test);
  catch {
    err=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  if (err=='Drv') bits|=1;
  test.first_drv_let='T';
  test.bd_signature=0;
  if ((*init)(&test)) bits|=2;
  test.type=BDT_NULL;
  test.flags=0;
  if (!(*init)(&test) && test.flags==BDF_INITIALIZED) bits|=4;
  if ((*init)(&test) && test.flags==BDF_INITIALIZED) bits|=8;
  return bits;
}

I64 OpticalMount(I64 mode)
{
  CBlkDev *master=Let2BlkDev('T'),*bd;
  CDrv *dv;
  Bool (*init)(CBlkDev *);
  I64 bits=0,k,reads,r,size=blkdev.cache_size,limit=size/BLK_SIZE/4&~3;
  init=&BlkDevInit;
  if (Let2Drv('Z',FALSE) || master->type!=BDT_ATAPI) return 0;
  bd=ATAMount('Z',BDT_ATAPI,master->base0,master->base1,master->unit);
  if (!bd) return 0;
  dv=Let2Drv('Z');
  if (mode&1) bd->flags&=~BDF_READ_CACHE;
  if (mode&2) bd->flags|=BDF_READ_ONLY_OVERRIDE;
  if (limit>0x800*4) limit=0x800*4;
  if (limit<128) limit=128;
  PUSHFD
  CLI
  // Keep the cached mount inside the shortest test DVD.
  if (!mode) {
    blkdev.cache_size=0x40000;
    limit=128;
  }
  reads=blkdev.read_cnt;
  k=Fs->swap_cnter;
  r=(*init)(bd);
  blkdev.cache_size=size;
  k=Fs->swap_cnter-k;
  reads=blkdev.read_cnt-reads;
  POPFD
  if (r && (bd->flags&(BDF_INITIALIZED|BDF_INIT_IN_PROGRESS))==BDF_INITIALIZED)
    bits|=1;
  if (bd->max_reads==limit && bd->max_writes==0xFFFF*4) bits|=2;
  if (!dv->owning_task && !bd->owning_task && !master->owning_task) bits|=4;
  if (mode) {
    if (dv->size==bd->max_blk+1 && dv->size>0 && !dv->drv_offset &&
        !dv->root_clus && dv->fs_type==FSt_ISO9660) bits|=8;
    if (!reads && k==1+2*(mode==2)) bits|=16;
  } else {
    if (dv->size>0 && dv->drv_offset==88 && dv->root_clus>0 &&
        dv->fs_type==FSt_REDSEA) bits|=8;
    if (reads>=16 && k>=3) bits|=16;
  }
  PUSHFD
  CLI
  k=Fs->swap_cnter;
  reads=blkdev.read_cnt;
  if ((*init)(bd) && Fs->swap_cnter==k && blkdev.read_cnt==reads) bits|=32;
  POPFD
  bd->flags&=~BDF_READ_ONLY_OVERRIDE;
  BlkDevDel(bd);
  return bits;
}

U0 OpticalSetup()
{
  I64 fields=OpticalFields,cases[4],i,callers=0;
  U8 *saved=DirCur;
  Bool raw;
  CKeyDevEntry *hook;
  for (i=0;i<4;i++) cases[i]=OpticalMount(i);
  raw=Raw(ON);
  optical_owner=Fs;
  hook=KeyDevAdd(NULL,&OpticalMessage,0x20000000);
  try callers=OpticalCheck;
  catch
    Fs->catch_except=TRUE;
  KeyDevRem(hook);
  optical_owner=NULL;
  Raw(raw);
  Cd(saved);
  Free(saved);
  "Optical setup %X %X %X %X %X %X DONE\n",
        fields,cases[0],cases[1],cases[2],cases[3],callers;
}
OpticalSetup;
