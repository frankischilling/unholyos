#assert sizeof(mem_boot_base)==4
#assert sizeof(sys_boot_blk)==4
#assert sizeof(sys_boot_patch_table_base)==4
#assert sizeof(sys_boot_src)==4
#assert sizeof(sys_run_level)==4
#assert sizeof(sys_compile_time)==8
#assert sizeof(sys_ctrl_alt_flags)==8
#assert sizeof(CKernel)==5280
#assert offset(CKernel.start)==60
#assert offset(CKernel.sys_gdt)==1056
#assert sizeof(CFAT32Boot)==512
#assert offset(CFAT32Boot.code)==90
#assert sizeof(CRedSeaBoot)==512
#assert offset(CRedSeaBoot.code)==48
#assert sizeof(CDolDocGlbls)==588
#assert offset(CDolDocGlbls.type_flags_chk_dup)==376

#ifaot
_import SYS_KERNEL U8 boot_payload_start[1];
_import SYS_KERNEL_END U8 boot_payload_end[1];
#else
#define boot_payload_start SYS_KERNEL
#define boot_payload_end SYS_KERNEL_END
#endif

I64 BootGlobalExport(U8 *name)
{
  CHash *entry=HashFind(name,Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (entry)
    return HashVal(entry);
  return 0;
}

I64 BootPatchExport(CBinFile *header,U8 *name)
{
  U8 *ptr=header(U8 *)+header->patch_table_offset,
     *end=header(U8 *)+header->file_size,*str;
  I64 type,value;
  while (end-ptr>=6 && (type=*ptr++)) {
    value=*ptr(U32 *)++;
    str=ptr;
    while (ptr<end && *ptr)
      ptr++;
    if (ptr==end)
      return 0;
    ptr++;
    // Export, absolute patch, and heap record types from KernelA.HH.
    if (16<=type<=19 && !StrCmp(str,name)) {
      if (!(type&1))
	value+=mem_boot_base;
      return value;
    }
    if (20<=type<=24) {
      if (type>=23)
	ptr+=8;
      else if (type>=21)
	ptr+=4;
      ptr+=value*4;
    }
  }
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
  if (checks&2 && BootPatchExport(header,"SYS_BOOT_SRC")==&sys_boot_src &&
      BootPatchExport(header,"SYS_COMPILE_TIME")==stamp &&
      BootPatchExport(header,"SYS_SEMAS")==BootGlobalExport("SYS_SEMAS") &&
      BootPatchExport(header,"SYS_SEMAS"))
    checks|=64;
  I64 start=boot_payload_start,end=boot_payload_end;
  if (start==mem_boot_base && end>start && !(end&15) && end<=sys_boot_patch_table_base &&
      BootPatchExport(header,"SYS_KERNEL")==start && BootPatchExport(header,"SYS_KERNEL_END")==end)
    checks|=128;
  "Boot globals %X DONE\n",checks;
}

BootGlobalsProbe;
