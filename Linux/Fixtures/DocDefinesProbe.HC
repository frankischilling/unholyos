Bool DocDefineEqual(U8 *name,U8 *fmt,I64 value)
{
  U8 expected[32];
  StrPrint(expected,fmt,value);
  return !StrCmp(Define(name),expected);
}

U0 DocDefinesProbe()
{
  I64 checks=0;
  CBinFile *bfh=mem_boot_base-sizeof(CBinFile);
  F64 years=(Now-Str2Date("8/1/2003"))/ToF64(1<<32)/CDATE_YEAR_DAYS;
  F64 printed_years=Str2F64(Define("DD_TEMPLEOS_AGE"));
  U8 *title=Define("DD_OS_NAME_VERSION");

  if (sizeof(mem_boot_base)==4 && sizeof(CBinFile)==32 &&
      bfh->file_size>=sizeof(CBinFile) &&
      DocDefineEqual("DD_KERNEL","%08X",bfh) &&
      DocDefineEqual("DD_KERNEL_END","%08X",bfh(I64)+bfh->file_size-1))
    checks|=1;
  if (MPN_VECT==0x97 && MP_VECT_ADDR==0x97000 &&
      DocDefineEqual("DD_MP_VECT","%08X",MP_VECT_ADDR) &&
      DocDefineEqual("DD_MP_VECT_END","%08X",
        MP_VECT_ADDR+COREAP_16BIT_INIT_END-COREAP_16BIT_INIT-1))
    checks|=2;
  if (sizeof(CFPU)==512 && sizeof(CSysFixedArea)==0x2000 &&
      offset(CSysFixedArea.boot_cpu)==0x200 &&
      offset(CSysFixedArea.adam)==0x300 &&
      offset(CSysFixedArea.sys_code_bp)==0x7A8 &&
      offset(CSysFixedArea.adam_hc)==0x1188 &&
      DocDefineEqual("DD_SYS_FIXED_AREA_BASE","%08X",SYS_FIXED_AREA) &&
      DocDefineEqual("DD_SYS_FIXED_AREA_END","%08X",SYS_FIXED_AREA+sizeof(CSysFixedArea)-1))
    checks|=4;
  if (DocDefineEqual("DD_MEM_HEAP_BASE","%08X",mem_heap_base) &&
      DocDefineEqual("DD_MEM_HEAP_LIMIT","%08X",mem_heap_limit) &&
      MEM_MIN_MEG==512 && DocDefineEqual("DD_MEM_MIN_MEG","%dMeg",MEM_MIN_MEG))
    checks|=8;
  if (DocDefineEqual("DD_UNCACHED_ALIAS","%010X",dev.uncached_alias) &&
      DocDefineEqual("DD_PHYSICAL_SPACE_END","%010X",mem_physical_space-1) &&
      DocDefineEqual("DD_MAPPED_SPACE_END","%010X",mem_mapped_space-1))
    checks|=16;
  if (JIFFY_FREQ==1000 && DocDefineEqual("DD_JIFFY_HZ","%dHz",JIFFY_FREQ))
    checks|=32;
  if (CDATE_YEAR_DAYS==365.24225 && printed_years>years-0.051 &&
      printed_years<years+0.051)
    checks|=64;
  if ((!StrCmp(title,"UnholyOS") || !StrCmp(title,"TempleOS V5.03")) &&
      !StrCmp(Define("DD_TEMPLEOS_LOC"),"80,849"))
    checks|=128;
  "Doc defines %X DONE\n",checks;
}

DocDefinesProbe;
