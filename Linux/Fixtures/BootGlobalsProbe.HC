#assert sizeof(mem_boot_base)==4
#assert sizeof(sys_boot_blk)==4
#assert sizeof(sys_boot_patch_table_base)==4
#assert sizeof(sys_boot_src)==4
#assert sizeof(sys_run_level)==4
#assert sizeof(sys_compile_time)==8
#assert sizeof(sys_ctrl_alt_flags)==8

I64 BootGlobalExport(U8 *name)
{
  CHash *entry=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (entry)
    return HashVal(entry);
  return 0;
}

U0 BootGlobalsProbe()
{
  I64 checks=0,flags=GetRFlags,keys;
  CBinFile *header=(mem_boot_base-sizeof(CBinFile));
  CDate *stamp=BootGlobalExport("SYS_COMPILE_TIME");
  if (&mem_boot_base==BootGlobalExport("MEM_BOOT_BASE") &&
      &sys_boot_blk==BootGlobalExport("SYS_BOOT_BLK") && sys_boot_blk>0)
    checks|=1;
  if (&sys_boot_patch_table_base==BootGlobalExport("SYS_BOOT_PATCH_TABLE_BASE") &&
      header->bin_signature==BIN_SIGNATURE_VAL &&
      header(U8 *)+header->patch_table_offset==sys_boot_patch_table_base)
    checks|=2;
  if (&sys_boot_src==BootGlobalExport("SYS_BOOT_SRC") &&
      &sys_run_level==BootGlobalExport("SYS_RUN_LEVEL") &&
      sys_boot_src.u16[0]==BOOT_SRC_DVD && Bt(&sys_run_level,RLf_VGA))
    checks|=4;
  if (stamp && &sys_compile_time==stamp && sys_compile_time.date>0 &&
      sys_compile_time.date==stamp->date && sys_compile_time.time==stamp->time)
    checks|=8;
  if (sys_ctrl_alt_flags==BootGlobalExport("SYS_CTRL_ALT_FLAGS"))
    checks|=16;
  CLI
  keys=sys_ctrl_alt_flags[0];
  sys_ctrl_alt_flags[0]=keys^0x8000000000000000;
  if (sys_ctrl_alt_flags[0]==(keys^0x8000000000000000))
    checks|=32;
  sys_ctrl_alt_flags[0]=keys;
  SetRFlags(flags);
  "Boot globals %X DONE\n",checks;
}

BootGlobalsProbe;
