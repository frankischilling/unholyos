// Compare native and HolyC prompts from Terry A. Davis's Kernel/KCfg.HC.
U0 KCfgInputKeys(U8 *s)
{
  while (*s)
    TaskMsg(Fs,NULL,MSG_KEY_DOWN,*s++,0,0);
}

CTask *cfg_probe_task;
I64 cfg_prompts;

Bool KCfgProbeKey(I64,I64)
{
  return FALSE;
}

Bool KCfgProbeText(U8 *s)
{
  if (Fs==cfg_probe_task) {
    if (StrMatch("First HD Drive:H",s)) cfg_prompts|=1;
    if (StrMatch("First CD Drive:X",s)) cfg_prompts|=2;
    if (StrMatch("First HD Drive:C",s)) cfg_prompts|=4;
    if (StrMatch("First CD Drive:T",s)) cfg_prompts|=8;
    if (StrMatch("Initializes glbl var memory",s)) cfg_prompts|=16;
    if (StrMatch("Include RAM Drv in Kernel.BIN.",s)) cfg_prompts|=32;
  }
  return FALSE;
}

U0 KCfgChoices()
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  CKeyDevEntry *hook;
  CKCfg *c;
  I64 bits=0,i;
  U8 *text;
  Bool raw=Raw(FALSE);
  Fs->put_doc=doc;
  cfg_probe_task=Fs;
  cfg_prompts=0;
  hook=KeyDevAdd(&KCfgProbeKey,&KCfgProbeText,0x20000000);
  KCfgInputKeys("?B\n128\n\n\n\n");
  c=KCfgNew;
  if (sizeof(CKCfg)==56 && CKCfg.opts==40 && CKCfg.boot_drv_let==53 &&
      c->boot_drv_let==Drv2Let) bits|=1;
  if (!StrCmp(c->home_dir,"::/Home") &&
      !StrCmp(c->dsk_cache_size_exp,"Scale2Mem(0x80000,0x8000000)")) bits|=2;
  for (i=0;i<CFG_OPTIONS_NUM && !c->opts[i];i++);
  if (i==CFG_OPTIONS_NUM && !c->dbg_distro_file && !c->dbg_distro_start)
    bits|=4;
  KCfgInputKeys("MemInit\n77\nMemInit\n\n");
  KCfgOptions(c);
  if (c->opts[CFG_MEM_INIT] || c->mem_init_val!=77) bits&=~4;
  KCfgDel(c);

  KCfgInputKeys("tB\n0x10000\n\n0\nhElP\nIgnoreThis\n"
    "MemInit\n\nHeapInit\n256\n165\nVarInit\n0x5A\n"
    "StaffMode\nHomeDir\n/Account\nNoMP\nTextMode\nDontProbe\n"
    "MountIDEAuto\nhxDbgDistro\nB:/Dbg.ISO.C\n0x4000000\n\n");
  c=KCfgNew;
  if (c->boot_drv_let=='T' && !StrCmp(c->dsk_cache_size_exp,"0")) bits|=8;
  for (i=0;i<CFG_OPTIONS_NUM && c->opts[i];i++);
  if (i==CFG_OPTIONS_NUM) bits|=16;
  if (c->mem_init_val==255 && c->heap_init_val==165 && c->var_init_val==90)
    bits|=32;
  if (!StrCmp(c->home_dir,"::/Account")) bits|=64;
  if (c->mount_ide_auto_hd_let=='H' && c->mount_ide_auto_cd_let=='X')
    bits|=128;
  if (!StrCmp(c->dbg_distro_file,"B:/Dbg.ISO.C") &&
      c->dbg_distro_start==0x4000000) bits|=256;
  text=DocSave(c->add_dev);
  if (StrMatch("bd=BlkDevNextFreeSlot('B',1);bd->unit=0;",text) &&
      StrMatch("bd->RAM_dsk=0;",text) && StrMatch("bd->max_blk=(0x10000)-1;",text) &&
      StrMatch("BlkDevAdd(bd,-9223372036854775808,0,0);",text)) bits|=512;
  Free(text);
  KCfgInputKeys("homeDIR\nD:/Users\nmountideauto\nja"
    "dbgdistro\nB:/Off.ISO.C\n0x200000\nheapinit\n99\n\n");
  KCfgOptions(c);
  if (!StrCmp(c->home_dir,"D:/Users") && c->opts[CFG_HOME_DIR] &&
      !c->opts[CFG_HEAP_INIT] && c->heap_init_val==99) bits|=1024;
  if (!c->opts[CFG_MOUNT_IDE_AUTO] && c->mount_ide_auto_hd_let=='J' &&
      c->mount_ide_auto_cd_let=='A' && !c->opts[CFG_DBG_DISTRO] &&
      c->dbg_distro_file && !StrCmp(c->dbg_distro_file,"B:/Off.ISO.C") &&
      c->dbg_distro_start==0x200000) bits|=2048;
  KCfgInputKeys("HomeDir\n::/Home\nMountIDEAuto\n??\n");
  KCfgOptions(c);
  if (!c->opts[CFG_HOME_DIR] && c->opts[CFG_MOUNT_IDE_AUTO] &&
      !c->mount_ide_auto_hd_let && !c->mount_ide_auto_cd_let) bits|=4096;
  KCfgDel(c);
  KeyDevRem(hook);
  Fs->put_doc=saved;
  Raw(raw);
  DocDel(doc);
  cfg_probe_task=NULL;
  if ((cfg_prompts&15)==15) bits|=8192;
  if ((cfg_prompts&48)==48) bits|=16384;
  if (LstMatch("Help",kernel_cfg_options)==CFG_HELP &&
      LstMatch("HomeDir",kernel_cfg_options)==CFG_HOME_DIR) bits|=32768;
  "Kernel choices %X DONE\n",bits;
}

KCfgChoices;
