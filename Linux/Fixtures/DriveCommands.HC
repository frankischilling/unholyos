// Terry A. Davis's Kernel/BlkDev/DskDrv.HC and DskBlkDev.HC.
// Use private records to exercise failures without issuing device commands.
U8 *drive_callers[46]={
  "DrvChk Drv2Let",
  "Let2Drv Drv",
  "Let2Drv DskChg",
  "Let2Drv Let2BlkDev DrvSerialNum",
  "Let2Drv Let2BlkDev DrvModelNum",
  "Let2Drv Let2BlkDev DrvIsWritable",
  "Let2Drv Let2BlkDev",
  "Let2Drv",
  "DrvChk Let2Drv Drv",
  "DrvChk Let2Drv DskChg",
  "DrvChk Let2Drv Let2BlkDev DrvSerialNum",
  "DrvChk Let2Drv Let2BlkDev DrvModelNum",
  "DrvChk Let2Drv Let2BlkDev DrvIsWritable",
  "DrvChk Let2Drv Let2BlkDev",
  "BlkDevChk Drv",
  "BlkDevChk Drv DskChg",
  "BlkDevChk Let2BlkDev DrvSerialNum",
  "BlkDevChk Let2BlkDev DrvModelNum",
  "BlkDevChk Let2BlkDev DrvIsWritable",
  "BlkDevChk Let2BlkDev",
  "BlkDevChk BlkDevLock DrvLock DskCacheInvalidate",
  "DrvChk DskCacheInvalidate",
  "DrvChk Drv2Let",
  "DrvChk Drv2Let Let2Let",
  "DrvChk Drv2Let Let2Let Let2BlkDevType",
  "DrvChk Drv2Let Let2Let DrvTextAttrGet",
  "DrvChk Drv2Let Let2Let DrvMap",
  "DrvChk Drv2Let Let2Let DrvMakeFreeSlot",
  "DrvChk Drv2Let Let2Let DrvNextFreeLet",
  "DrvChk Drv2Let Let2Let Let2BlkDevType BlkDevNextFreeSlot",
  "DrvChk Let2Drv",
  "Let2Drv BlkDevInit Drv",
  "Let2Drv BlkDevInit DskChg",
  "Let2Drv BlkDevInit DskCacheInvalidate",
  "Let2Drv BlkDevInit DskCacheInvalidate",
  "Let2Drv BlkDevInit DskChg Drv",
  "Let2Drv BlkDevInit DskCacheInvalidate DskChg",
  "Let2Drv Let2BlkDev DrvModelNum DrvRep",
  "Let2Drv BlkDevInit BlkRead",
  "Let2Drv BlkDevInit BlkWrite",
  "Let2Drv BlkDevInit BlkWrite BlkWriteZero",
  "Let2Drv BlkDevInit BlkRead RedSeaValidate",
  "Let2Drv BlkDevInit BlkRead",
  "Let2Drv BlkDevInit BlkWrite",
  "Let2Drv BlkDevInit BlkWrite BlkWriteZero",
  "Let2Drv BlkDevInit BlkRead RedSeaValidate"
};

Bool DriveChain(I64 m)
{
  I64 i,off,n,*bp=Fs->except_rbp;
  CHash *h;
  U8 *names=drive_callers[m];
  for (i=0;i<TASK_EXCEPT_CALLERS;i++) {
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) return FALSE;
    h=FunSegFind(bp[1],&off);
    if (!h || !ChkPtr(h) || !h->str || !ChkPtr(h->str) || off<=0) return FALSE;
    if (!*names) {
      if (StrCmp(h->str,"DriveFault")) return FALSE;
      names="DriveCommands";
    } else {
      n=StrLen(h->str);
      if (!n || StrNCmp(names,h->str,n) || names[n] && names[n]!=' ') return FALSE;
      names+=n;
      if (*names) names++;
      else if (!StrCmp(h->str,"DriveCommands")) return TRUE;
    }
    bp=*bp;
  }
  return FALSE;
}

Bool DriveFault(I64 m)
{
  CDrv *prev=Fs->cur_dv,*saved=blkdev.let_to_drv['Z'-'A'],dv;
  CBlkDev bd;
  I64 tag='Drv',let='!';
  CDrv *table=NULL,*drvs=blkdev.drvs;
  Bool caught=FALSE;
  U8 *rsp,*dir=Fs->cur_dir,buf[BLK_SIZE];
  Bool (*valid)(U8);
  valid=&RedSeaValidate;
  if (m>=14 && m<=20) tag='BlkDev';
  MemSet(&dv,0,sizeof(CDrv));
  MemSet(&bd,0,sizeof(CBlkDev));
  dv.drv_let='Z';
  dv.bd=&bd;
  dv.fs_type=FSt_REDSEA;
  bd.type=BDT_RAM;
  bd.first_drv_let='Z';
  bd.flags=BDF_INITIALIZED;
  blkdev.let_to_drv['Z'-'A']=&dv;
  if (m>=8) let='Z';
  if (m>=14 && m<=20 || m>=31) dv.dv_signature=DRV_SIGNATURE_VAL;
  if (m>=31) {
    bd.bd_signature=BD_SIGNATURE_VAL;
    bd.first_drv_let='!';
    if (m==32 || m==34 || m==35 || m>=42) bd.flags=0;
    if (m==35 || m==36) bd.flags|=BDF_REMOVABLE;
  }
  if (m>=22 && m<=30) Fs->cur_dv=&dv;
  if (m==37) {
    table=CAlloc(DRVS_NUM*sizeof(CDrv));
    table[0].drv_let='!';
    table[0].bd=&bd;
    table[0].dv_signature=DRV_SIGNATURE_VAL;
    blkdev.drvs=table;
  }
  rsp=GetRSP;
  try {
    switch (m) {
      case 0: Drv2Let(&dv);break;
      case 1: case 8: case 14: case 31: case 35: Drv(let);break;
      case 2: case 9: case 15: case 32: case 36: DskChg(let);break;
      case 3: case 10: case 16: DrvSerialNum(let);break;
      case 4: case 11: case 17: DrvModelNum(let);break;
      case 5: case 12: case 18: DrvIsWritable(let,TRUE);break;
      case 6: case 13: case 19: Let2BlkDev(let);break;
      case 7: Let2Drv(let);break;
      case 20: case 21: case 33: case 34: DskCacheInvalidate(&dv);break;
      case 22: Drv2Let;break;
      case 23: Let2Let;break;
      case 24: Let2BlkDevType(0);break;
      case 25: DrvTextAttrGet;break;
      case 26: DrvMap(0,&dv);break;
      case 27: DrvMakeFreeSlot(0);break;
      case 28: DrvNextFreeLet(0);break;
      case 29: BlkDevNextFreeSlot(0,BDT_RAM);break;
      case 30: Let2Drv;break;
      case 37: DrvRep;break;
      case 38: case 42: BlkRead(&dv,buf,0,1);break;
      case 39: case 43: BlkWrite(&dv,buf,0,1);break;
      case 40: case 44: BlkWriteZero(&dv,0,1);break;
      case 41: case 45: (*valid)('Z');break;
    }
  } catch {
    Fs->catch_except=TRUE;
    caught=Fs->cur_dv==prev || m>=22 && m<=30 && Fs->cur_dv==&dv;
    Fs->cur_dv=prev;
    blkdev.drvs=drvs;
    caught=caught && Fs->except_ch==tag && DriveChain(m);
  }
  Fs->cur_dv=prev;
  blkdev.let_to_drv['Z'-'A']=saved;
  blkdev.drvs=drvs;
  Free(table);
  if (rsp!=GetRSP || dir!=Fs->cur_dir || dv.owning_task || bd.owning_task ||
      dv.locked_flags || bd.locked_flags) return FALSE;
  return caught;
}

I64 DriveSelection()
{
  CDrv *saved=blkdev.let_to_drv['Z'-'A'],*prev=Fs->cur_dv,dv;
  CBlkDev bd;
  U16 id[256];
  I64 i,bits=0,k;
  U8 *old=DirCur,*m,*s;
  MemSet(&dv,0,sizeof(CDrv));
  MemSet(&bd,0,sizeof(CBlkDev));
  dv.dv_signature=DRV_SIGNATURE_VAL;
  dv.bd=&bd;
  dv.fs_type=FSt_REDSEA;
  bd.bd_signature=BD_SIGNATURE_VAL;
  bd.flags=BDF_INITIALIZED;
  bd.first_drv_let='Z';
  bd.type=BDT_RAM;
  if (DrvMap('z',&dv) && Drv2Let(&dv)=='Z' && Let2Drv('Z')==&dv &&
      Let2BlkDev('z')==&bd) bits|=1;
  if (!DrvModelNum('Z') && !DrvSerialNum('Z')) bits|=2;
  MemSet(id,' ',sizeof(id));
  MemCpy(id+10,"  AB.12345",10);
  MemCpy(id+27,"  A test model  ",16);
  for (i=0;i<256;i++) id[i]=EndianU16(id[i]);
  bd.dev_id_record=id;
  m=DrvModelNum('z');
  s=DrvSerialNum('Z');
  if (m && !StrCmp(m,"A test model")) bits|=4;
  if (s && !StrCmp(s,"AB.12345")) bits|=8;
  Free(m);
  Free(s);
  if (Drv('z') && Fs->cur_dv==&dv && !StrCmp(Fs->cur_dir,"/")) bits|=16;
  if (Drv2Let=='Z' && Let2Let=='Z' && Let2BlkDevType(0)==BDT_ATAPI &&
      DrvTextAttrGet==DrvTextAttrGet('Z') && Let2Drv==&dv && DrvMap(0,&dv))
    bits|=32;
  if (DrvLock(&dv)) {
    PUSHFD
    CLI
    k=Fs->swap_cnter;
    DskCacheInvalidate(&dv);
    DskChg('Z');
    if (k==Fs->swap_cnter && dv.owning_task==Fs && bd.owning_task==Fs)
      bits|=64;
    POPFD
    DrvUnlock(&dv);
  }
  if (Cd(old) && Fs->cur_dv==prev && !dv.owning_task && !bd.owning_task)
    bits|=128;
  blkdev.let_to_drv['Z'-'A']=saved;
  Free(old);
  return bits;
}

Bool DriveMemory(I64 m)
{
  CDrv *old=blkdev.let_to_drv['Z'-'A'],*prev=Fs->cur_dv,dv;
  CBlkDev bd;
  CRedSeaBoot *br;
  CDirEntry *dot,*up;
  U8 *dir=DirCur,*rsp=GetRSP,*disk,buf[BLK_SIZE];
  Bool (*init)(CBlkDev *b),(*valid)(U8),ok=FALSE;
  U0 (*invalidate)(CDrv *d);
  I64 k,off=0,flags=0,n=m&7,rf,id;
  init=&BlkDevInit;
  valid=&RedSeaValidate;
  invalidate=&DskCacheInvalidate2;
  if (m&8) off=8;
  if (m&16) flags=BDF_READ_CACHE;
  MemSet(&dv,0,sizeof(CDrv));
  MemSet(&bd,0,sizeof(CBlkDev));
  dv.dv_signature=DRV_SIGNATURE_VAL;
  dv.drv_let='Z';
  dv.bd=&bd;
  bd.bd_signature=BD_SIGNATURE_VAL;
  bd.first_drv_let='Z';
  bd.type=BDT_RAM;
  bd.blk_size=BLK_SIZE;
  bd.init_root_dir_blks=3;
  bd.drv_offset=dv.drv_offset=off;
  bd.max_blk=255;
  bd.flags=flags;
  if (off) {
    bd.RAM_dsk=CAlloc(256*BLK_SIZE);
    bd.RAM_dsk[off*BLK_SIZE-1]=91;
    bd.RAM_dsk[(off+10)*BLK_SIZE]=92;
  }
  if (n==7) dv.fs_type=FSt_REDSEA;
  blkdev.let_to_drv['Z'-'A']=&dv;
  MemSet(buf,0x34,BLK_SIZE);
  rf=GetRFlags;
  try {
    CLI
    k=Fs->swap_cnter;
    switch (n) {
      case 0:ok=(*init)(&bd);break;
      case 1:ok=Drv('Z');break;
      case 2:DskChg('Z');ok=TRUE;break;
      case 3:DskCacheInvalidate(&dv);ok=TRUE;break;
      case 4:ok=BlkRead(&dv,buf,off,1);break;
      case 5:ok=BlkWrite(&dv,buf,off+10,1);break;
      case 6:BlkWriteZero(&dv,off+10,1);ok=TRUE;break;
      case 7:ok=(*valid)('Z');break;
    }
    k=Fs->swap_cnter-k;
    SetRFlags(rf);
    disk=bd.RAM_dsk;
    if (!off && disk) {
      // AMAlloc can return pages from an older volume. Check its boot
      // record before forcing a fresh format on the same allocation.
      br=disk;
      ok=ok && bd.max_blk==MSize(disk)/BLK_SIZE-1 &&
         br->signature==MBR_PT_REDSEA && br->signature2==0xAA55 &&
         dv.size==br->sects && dv.root_clus==br->root_clus &&
         dv.data_area==br->bitmap_sects && dv.fat1==1 && dv.fat2==1 &&
         !dv.owning_task && !bd.owning_task;
      if (n==4) ok=ok && !MemCmp(buf,br,BLK_SIZE);
      if (flags) (*invalidate)(&dv);
      br->signature=0;
      bd.flags=flags;
      ok=ok && (*init)(&bd) && bd.RAM_dsk==disk;
    }
    if (off && disk) {
      // A new disk releases the controller and drive after validation
      // and format. DskCacheInvalidate already holds both locks.
      ok=ok && bd.max_blk==255 && disk[off*BLK_SIZE-1]==91 &&
         k==5+2*(n==2)-2*(n>=3)+(n==6)+2*!!flags;
      if (n==5) ok=ok && !MemCmp(buf,disk+(off+10)*BLK_SIZE,BLK_SIZE);
      else if (n==6) ok=ok && !disk[(off+10)*BLK_SIZE];
      else ok=ok && disk[(off+10)*BLK_SIZE]==92;
    }
    ok=ok && disk && dv.fs_type==FSt_REDSEA && dv.spc==1 &&
       dv.size==bd.max_blk+1-off && dv.root_clus==off+2 &&
       dv.data_area==off+1 && dv.fat1==off+1 && dv.fat2==off+1 &&
       dv.cur_fat_blk && !dv.cur_fat_blk_num && !dv.fat_blk_dirty &&
       bd.flags==(flags|BDF_INITIALIZED) && !dv.owning_task && !bd.owning_task &&
       !dv.locked_flags && !bd.locked_flags &&
       (Fs->cur_dv==&dv)==(n==1 || n==2);
    if (ok) {
      br=disk+off*BLK_SIZE;
      dot=disk+dv.root_clus*BLK_SIZE-offset(CDirEntry.start);
      up=dot(U8 *)+CDIR_SIZE;
      ok=br->signature==MBR_PT_REDSEA && br->signature2==0xAA55 &&
         br->root_clus==dv.root_clus && br->bitmap_sects==1 &&
         br->drv_offset==off && br->sects==dv.size &&
         !StrCmp(dot->name,".") && !StrCmp(up->name,"..") &&
         dot->size==3*BLK_SIZE && !up->size &&
         dot->clus==dv.root_clus && up->clus==dv.root_clus &&
         disk[dv.fat1*BLK_SIZE]==15 &&
         !MemCmp(disk+dv.fat1*BLK_SIZE,dv.cur_fat_blk,BLK_SIZE);
      if (off && n==4) ok=ok && !MemCmp(buf,br,BLK_SIZE);
      if (ok) {
        // A valid volume can be shorter than its device.
        if (flags) (*invalidate)(&dv);
        id=br->unique_id;
        br->sects--;
        disk[dv.fat1*BLK_SIZE]=31;
        disk[(off+20)*BLK_SIZE]=77;
        bd.flags=flags;
        dv.size=dv.root_clus=0;
        ok=(*init)(&bd) && bd.RAM_dsk==disk && id==br->unique_id &&
           dv.size==bd.max_blk-off && dv.size==br->sects &&
           disk[dv.fat1*BLK_SIZE]==31 && *dv.cur_fat_blk(U8 *)==31 &&
           dv.root_clus==br->root_clus && disk[(off+20)*BLK_SIZE]==77 &&
           !dv.owning_task && !bd.owning_task;
      }
    }
  } catch {
    SetRFlags(rf);
    Fs->catch_except=TRUE;
    ok=FALSE;
  }
  if (Fs->cur_dv!=prev) Cd(dir);
  blkdev.let_to_drv['Z'-'A']=old;
  if (flags) (*invalidate)(&dv);
  DrvDel(&dv);
  Free(bd.RAM_dsk);
  Free(dir);
  return ok && GetRSP==rsp;
}

I64 DriveResident()
{
  CDrv *old=blkdev.let_to_drv['Z'-'A'],dv;
  CBlkDev bd;
  CHash *entry;
  U8 *file="Z:/CacheResident.BIN.C",*dir=DirCur;
  I64 m,bits=0;
  MemSet(&dv,0,sizeof(CDrv));
  MemSet(&bd,0,sizeof(CBlkDev));
  dv.dv_signature=DRV_SIGNATURE_VAL;
  dv.drv_let='Z';
  dv.bd=&bd;
  dv.fs_type=FSt_REDSEA;
  bd.bd_signature=BD_SIGNATURE_VAL;
  bd.first_drv_let='Z';
  bd.type=BDT_RAM;
  blkdev.let_to_drv['Z'-'A']=&dv;
  for (m=0;m<4;m++) {
    entry=HashGenericAdd(file,HTT_FILE,AStrNew("RAM"),3,0,adam_task);
    bd.flags=BDF_INITIALIZED|BDF_REMOVABLE;
    if (m&1) bd.flags|=BDF_READ_CACHE;
    if (m&2) DskChg('Z');
    else DskCacheInvalidate(&dv);
    if (HashFind(file,adam_task->hash_table,HTT_FILE)==entry) {
      Bts(&bits,m);
      HashRemDel(entry,adam_task->hash_table);
    }
  }
  Cd(dir);
  Free(dir);
  blkdev.let_to_drv['Z'-'A']=old;
  return bits;
}

U0 DriveCommands()
{
  I64 i,bits=0,sel=0,ram=0,resident=0;
  Bool old=Silent(TRUE);
  if (!Let2Drv('Z',FALSE)) {
    for (i=0;i<46;i++)
      if (DriveFault(i)) Bts(&bits,i);
    sel=DriveSelection;
    for (i=0;i<32;i++)
      if (DriveMemory(i)) Bts(&ram,i);
    resident=DriveResident;
  }
  Silent(old);
  "Drive commands %X %X %X %X DONE\n",bits,sel,ram,resident;
}
DriveCommands;
