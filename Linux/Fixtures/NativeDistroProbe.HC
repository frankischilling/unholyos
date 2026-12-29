// KMain.HC embeds the expanded BINFILE immediately before the patch table.
Bool NativeDistroDVD(U8 *keys,U8 *mount=NULL)
{
  U8 *boot="B:/KernelTree/0000Boot/0000Kernel.BIN.C";
  CHashExport *entry=HashFind("NativeKernelConfigFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*configure)(U8 *elf,U8 *output,CKCfg *c,CHeapCtrl *heap);
  CBinFile *bfh=FileRead("T:/ExpectedKernel.BIN.C");
  CKCfg *c;
  U8 *input,*p,*options;
  Bool ok;
  if (!bfh || !entry || !*keys) {
    Free(bfh);
    return FALSE;
  }
  configure=entry->val;
  // Replace the final blank option with the interactive DbgDistro prompts.
  input=StrNew(keys);
  input[StrLen(input)-1]=0;
  p=options=MStrPrint("%sDbgDistro\nB:/Distro.BIN.Z\n0x%X\n\n",input,
                      0x7C00+bfh->patch_table_offset+16);
  Free(input);
  Free(bfh);
  while (*p)
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,*p++,0,0);
  Free(options);
  c=KCfgNew;
  if (mount) {
    DocDel(c->add_dev);
    c->add_dev=DocNew;
    DocPrint(c->add_dev,"%s",mount);
  }
  ok=c->dbg_distro_file && c->dbg_distro_start &&
     FileWrite(c->dbg_distro_file,"TOSdebug!",9) &&
     !configure("T:/Kernel.elf","B:/DistroKernel.BIN.C",c,Fs->data_heap) &&
     !configure("T:/0000Boot/0000Kernel.BIN.C",boot,c,Fs->data_heap) &&
     KernelBytesMatch("B:/DistroKernel.BIN.C",boot);
  KCfgDel(c);
  if (!ok || RedSeaISO("B:/Distro.ISO.C","B:/KernelTree",boot)<=0)
    return FALSE;
  Free(kernel_dvd);
  kernel_dvd=FileRead("B:/Distro.ISO.C",&kernel_dvd_size);
  return kernel_dvd!=NULL;
}

CBlkDev *native_debug_disk=NULL;

// TOS_DVD_DBG_CFG with space for the native compiler and a filled heap.
Bool EmbeddedDebugDVD(Bool iso9660)
{
  U8 *boot="A:/Dbg/Kernel.BIN.C",*out;
  U8 *keys="AA0x1000000\n4096\nB\nScale2Mem(2048,0x40000)\n\n\n"
           "NoMP\nTextMode\nDontProbe\nMemInit\n169\nDbgDistro\n"
           "T:/DbgDistro.BIN.Z\n0x1000000\n\n";
  CHashExport *entry=HashFind("NativeKernelConfigFile",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  I64 (*configure)(U8 *elf,U8 *output,CKCfg *c,CHeapCtrl *heap);
  CBlkDev *bd;
  CKCfg *c;
  I64 result;
  if (!entry) return FALSE;
  if (!iso9660) {
    bd=BlkDevNextFreeSlot('A',BDT_RAM);
    bd->max_blk=0x1FFFF;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !DirMk("A:/Dbg"))
      return FALSE;
    native_debug_disk=bd;
    configure=entry->val;
    while (*keys)
      TaskMsg(Fs,NULL,MSG_KEY_DOWN,*keys++,0,0);
    c=KCfgNew;
    result=configure("T:/Kernel.elf",boot,c,Fs->data_heap);
    KCfgDel(c);
    if (result) return FALSE;
    out="A:/Debug.ISO.C";
    if (RedSeaISO(out,"A:/Dbg",boot)<=0) return FALSE;
  } else {
    out="A:/Debug.ISO";
    if (ISO9660ISO(out,"A:/Dbg/*",NULL,boot)<=0) return FALSE;
  }
  Free(kernel_dvd);
  kernel_dvd=FileRead(out,&kernel_dvd_size);
  return kernel_dvd!=NULL;
}

// A DVD can use its last block. Free the nested test image on the RAM
// copy so Adam can create ~/Registry.HC.Z during the warm boot.
Bool NativeRAMVolume()
{
  CBlkDev *bd=Let2BlkDev('A',FALSE);
  U8 *old;
  Bool ok;
  if (!bd || bd!=native_debug_disk || bd->type!=BDT_RAM ||
      !kernel_dvd || kernel_dvd_size<=88*BLK_SIZE || kernel_dvd_size%BLK_SIZE)
    return FALSE;
  old=bd->RAM_dsk;
  BlkDevDel(bd);
  native_debug_disk=NULL;
  Free(old);
  bd=BlkDevNextFreeSlot('A',BDT_RAM);
  bd->RAM_dsk=kernel_dvd;
  bd->drv_offset=88;
  bd->max_blk=kernel_dvd_size/BLK_SIZE-1;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return FALSE;
  ok=Del("A:/Probe.ISO.C",,,FALSE)==1 && FileFind("A:/TOSCfg.HC");
  BlkDevDel(bd);
  return ok;
}
