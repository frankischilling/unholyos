// Terry A. Davis's Kernel/BlkDev/DskAddDev.HC and DskFmt.HC.
// Only the partition runner's private three-volume disk has this layout.
#assert sizeof(CBlkDev)==124
#assert offset(CBlkDev.lock_fwding)==0
#assert offset(CBlkDev.first_drv_let)==28
#assert offset(CBlkDev.file_dsk_name)==84

Bool SetupRaw(U8 *name,I64 addr)
{
  CHashExport *e=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  return e && e->type&HTF_IMM && e->val==addr &&
        !HashFind(name,Fs->hash_table,HTT_FUN);
}

Bool SetupType(CBlkDev *bd,U8 let,I64 table)
{
  Bool (*set_type)(U8,I64);
  CMasterBoot saved,expected,actual;
  Bool okay;
  set_type=&DrvTypeSet;
  ATAReadBlks(bd,&saved,table,1);
  MemCpy(&expected,&saved,BLK_SIZE);
  expected.p[0].active=0x80;
  expected.p[0].type=0x88;
  okay=(*set_type)(let,FSt_REDSEA);
  ATAReadBlks(bd,&actual,table,1);
  if (MemCmp(&actual,&expected,BLK_SIZE)) okay=FALSE;
  expected.p[0].type=0x0B;
  if (!(*set_type)(let,FSt_FAT32)) okay=FALSE;
  ATAReadBlks(bd,&actual,table,1);
  if (MemCmp(&actual,&expected,BLK_SIZE)) okay=FALSE;
  ATAWriteBlks(bd,&saved,table,1);
  return okay;
}

U0 DeviceSetupProbe()
{
  U0 (*fwd)(CBlkDev *);
  I64 (*get_hex)();
  Bool (*set_type)(U8,I64);
  CDrv *c=Let2Drv('C',FALSE),*d=Let2Drv('D',FALSE),*e=Let2Drv('E',FALSE);
  CBlkDev *bd,*dvd=Let2BlkDev('T'),tmp;
  I64 bits=0,flags;
  U8 *stk=GetRSP;
  if (!c || !d || !e || !(bd=c->bd) || bd!=d->bd || bd!=e->bd ||
        bd->type!=BDT_ATA || bd->max_blk!=282435 || c->drv_offset!=2048 ||
        d->drv_offset!=134241 || e->drv_offset!=266434 ||
        e->fs_type!=FSt_FAT32) return;
  if (SetupRaw("BlkDevLockFwdingSet",&BlkDevLockFwdingSet) &&
        SetupRaw("SysGetI64",&SysGetI64) &&
        SetupRaw("DrvTypeSet",&DrvTypeSet)) bits|=1;
  fwd=&BlkDevLockFwdingSet;
  MemSet(&tmp,0,sizeof(CBlkDev));
  tmp.type=BDT_ATAPI;
  tmp.base0=bd->base0;
  (*fwd)(&tmp);
  if (tmp.lock_fwding==bd) bits|=2;
  tmp.type=BDT_ATA;
  tmp.base0=dvd->base0;
  (*fwd)(&tmp);
  if (tmp.lock_fwding==dvd) bits|=4;
  tmp.type=BDT_RAM;
  (*fwd)(&tmp);
  if (tmp.lock_fwding==dvd) bits|=8;
  tmp.type=BDT_ISO_FILE_READ;
  tmp.file_dsk_name="d:/Sample.ISO.C";
  (*fwd)(&tmp);
  if (tmp.lock_fwding==bd) bits|=16;
  tmp.type=BDT_ISO_FILE_WRITE;
  tmp.file_dsk_name="T:/Sample.ISO.C";
  (*fwd)(&tmp);
  if (tmp.lock_fwding==dvd) bits|=32;
  get_hex=&SysGetI64;
  PostMsg(Fs,MSG_KEY_DOWN,'1',0);
  PostMsg(Fs,MSG_KEY_DOWN,'2',0);
  PostMsg(Fs,MSG_KEY_DOWN,CH_BACKSPACE,0);
  PostMsg(Fs,MSG_KEY_DOWN,'f',0);
  PostMsg(Fs,MSG_KEY_DOWN,'0',0);
  PostMsg(Fs,MSG_KEY_DOWN,'\n',0);
  if ((*get_hex)()==0x1F0) bits|=64;
  flags=bd->flags;
  bd->flags&=~BDF_READ_ONLY;
  set_type=&DrvTypeSet;
  try {
    (*set_type)('E',0x100000002);
  } catch {
    if (Fs->except_ch=='Drv') bits|=2048;
    Fs->catch_except=TRUE;
  }
  if (SetupType(bd,'c',0)) bits|=128;
  if (SetupType(bd,'D',134178)) bits|=256;
  if (SetupType(bd,'E',266371)) bits|=512;
  bd->flags=flags;
  if (GetRSP==stk) bits|=1024;
  "Device setup %X DONE\n",bits;
}

DeviceSetupProbe;
