_extern SYS_VAR_INIT_FLAG U8 local_aot_init_flag;
_extern SYS_VAR_INIT_VAL U8 local_aot_init_val;

I64 LocalInitAOTProbe()
{
  U8 noreg old_flag=local_aot_init_flag,noreg old_val=local_aot_init_val;
  U8 *src="B:/LocalInitSeed.HC",*bin="B:/LocalInitSeed.BIN.Z",*entry;
  // Cmp starts with the primitive types in the TempleOS assembler table.
  U8 *source="I64i LocalInitSeed() { U8 noreg buf[7];"
             "return (&buf[0])(I64i *)[0]; }"
             "public I64i LocalInitAOTStatic() { static I64i saved; return saved; }";
  CBinFile *module;
  CBlkDev *ram;
  CHash *saved_fn;
  I64 errs=-1,checks=0;

  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=511;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  if (FileWrite(src,source,StrLen(source))) {
    local_aot_init_flag=TRUE;
    local_aot_init_val=0xC3;
    errs=Cmp(src,,bin);
    local_aot_init_flag=old_flag;
    local_aot_init_val=old_val;
  }
  if (errs || !(module=Load(bin,LDF_JUST_LOAD|LDF_SILENT)) ||
      module->patch_table_offset<=sizeof(CBinFile))
    return FALSE;
  entry=module(U8 *)+sizeof(CBinFile);
  if (entry(U32 *)[0]==0xEC8B4855 && Call(entry)==0xC3C3C3C3C3C3C3C3)
    checks|=1;
  saved_fn=HashFind("LocalInitAOTStatic",Fs->hash_table,HTT_EXPORT_SYS_SYM);
  if (saved_fn && !Call(HashVal(saved_fn))) checks|=2;
  return checks;
}

"AOT local init %d DONE\n",LocalInitAOTProbe;
