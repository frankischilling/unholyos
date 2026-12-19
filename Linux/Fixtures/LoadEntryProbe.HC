// Exercise Terry A. Davis's Kernel/KLoad.HC using a private hash table.
U8 *LoadProbeRecord(U8 *p,U8 type,U32 value,U8 *name)
{
  *p++=type;
  *p(U32 *)=value;
  p+=4;
  StrCpy(p,name);
  return p+StrLen(name)+1;
}

U0 LoadEntryProbe()
{
  U0 (*one)(U8 **,U8 *,I64),(*pass)(U8 *,U8 *,I64),(*kernel)();
  CHashTable *table=HashTableNew(1024),*saved=Fs->hash_table;
  CHashImport *waiting;
  CHashExport *code,*data,*exported;
  CHashGeneric *module;
  U8 *stk=GetRSP,*base=CAlloc(128),*records=CAlloc(512),*p,*next,*src;
  I64 bits=0;
  one=&LoadOneImport;
  pass=&LoadPass1;
  kernel=&LoadKernel;
  table->next=saved;
  Fs->hash_table=table;

  p=LoadProbeRecord(records,IET_IMM_I64,0,"LoadEntryLater");
  p=LoadProbeRecord(p,IET_MAIN,0,"");
  p=LoadProbeRecord(p,IET_REL_I32,8,"");
  next=p;
  p=LoadProbeRecord(p,IET_REL32_EXPORT,100,"LoadEntryLater");
  *p=IET_END;
  src=records;
  (*one)(&src,base,LDF_SILENT);
  waiting=HashSingleTableFind("LoadEntryLater",table,HTT_IMPORT_SYS_SYM);
  if (src==next && waiting && waiting->module_header_entry==records &&
      waiting->module_base==base && !*base(I64 *)) bits|=1;
  (*pass)(next,base,0);
  if (waiting && waiting->type==HTT_INVALID && *base(I64 *)==base+100 &&
      base[8](U32)==88) bits|=2;

  p=LoadProbeRecord(records,IET_IMM_U8,16,"LoadEntryValue");
  p=LoadProbeRecord(p,IET_IMM_U16,18,"");
  p=LoadProbeRecord(p,IET_IMM_U32,20,"");
  next=p;
  p=LoadProbeRecord(p,IET_IMM64_EXPORT,0x12345678,"LoadEntryValue");
  *p=IET_END;
  (*pass)(next,base,0);
  src=records;
  (*one)(&src,base,0);
  if (src==next && base[16]==0x78 && base[18](U16)==0x5678 &&
      base[20](U32)==0x12345678) bits|=4;
  p=LoadProbeRecord(records,IET_REL_I8,24,"LoadEntryLater");
  p=LoadProbeRecord(p,IET_REL_I16,26,"");
  // A new name ends the import group. An unnamed MAIN has no patch width.
  p=LoadProbeRecord(p,IET_MAIN,0,"");
  p=LoadProbeRecord(p,IET_REL_I64,32,"");
  *p=IET_END;
  src=records;
  (*one)(&src,base,0);
  if (src==p && base[24]==75 && base[26](U16)==72 && base[32](I64)==60)
    bits|=8;

  p=LoadProbeRecord(records,IET_ABS_ADDR,1,"");
  *p(U32 *)=40;
  p+=4;
  p=LoadProbeRecord(p,IET_ZEROED_CODE_HEAP,1,"LoadEntryCode");
  *p(U32 *)=16;
  p[4](U32)=44;
  p+=8;
  p=LoadProbeRecord(p,IET_ZEROED_DATA_HEAP,1,"LoadEntryData");
  *p(I64 *)=32;
  p[8](U32)=48;
  p+=12;
  *p=IET_END;
  base[40](U32)=7;
  base[44](U32)=2;
  base[48](I64)=3;
  (*pass)(records,base,0);
  code=HashSingleTableFind("LoadEntryCode",table,HTT_EXPORT_SYS_SYM);
  data=HashSingleTableFind("LoadEntryData",table,HTT_EXPORT_SYS_SYM);
  if (code && data && base[40](U32)==(base+7)(U32) &&
      base[44](U32)==(code->val+2)(U32) && base[48](I64)==data->val+3 &&
      !*code->val(I64 *) && !*data->val(I64 *)) bits|=16;
  if (code) Free(code->val);
  if (data) Free(data->val);
  records[10]=IET_END;
  (*pass)(records,base,LDF_NO_ABSS);
  if (base[40](U32)==(base+7)(U32)) bits|=32;

  (*kernel)();
  module=HashSingleTableFind(KERNEL_MODULE_NAME,table,HTT_MODULE);
  exported=HashSingleTableFind("LoadPass1",table,HTT_EXPORT_SYS_SYM);
  if (module && module->user_data0==mem_boot_base-sizeof(CBinFile) &&
      exported && exported->val==pass) bits|=64;
  Fs->hash_table=saved;
  table->next=NULL;
  HashTableDel(table);
  Free(base);
  Free(records);
  if (stk==GetRSP) bits|=128;
  "Load entries %X DONE\n",bits;
}

LoadEntryProbe;
