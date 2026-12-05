#define LOCAL_EXTERN_EXPORT 16
#define LOCAL_EXTERN_ABS_ADDR 20

U0 AOTLocalExternBuild()
{
  CBlkDev *ram;
  CBinFile *file,*loaded;
  CHash *answer;
  U8 *patch,*name;
  I64 errs,runtime_errs,checks=0,exported=0,imported=0,type,value;

  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=511;
    if (BlkDevAdd(ram,,FALSE,TRUE)!=1) return;
  }
  errs=Cmp("::/AOTLocalExternProbe.HC",,"B:/AOTLocalExtern.BIN.Z");
  runtime_errs=Cmp("::/AOTRuntimeExternProbe.HC",,"B:/AOTRuntimeExtern.BIN.Z");
  "Local extern compile %d %d\n",errs,runtime_errs;
  if (!errs) {
    file=FileRead("B:/AOTLocalExtern.BIN.Z");
    if (file) {
      patch=file(U8 *)+file->patch_table_offset;
      while (type=*patch) {
        value=patch[1](U32);
        name=patch+5;
        if (!StrCmp(name,"DrvTextAttrGet")) {
          if (type==LOCAL_EXTERN_EXPORT)
            exported++;
          else
            imported++;
        }
        patch=name+StrLen(name)+1;
        if (type==LOCAL_EXTERN_ABS_ADDR)
          patch+=4*value;
      }
      if (exported==1 && !imported) checks|=1;
      Free(file);
    }
    loaded=Load("B:/AOTLocalExtern.BIN.Z",LDF_SILENT);
    answer=HashFind("LocalExternAnswer",Fs->hash_table,HTT_EXPORT_SYS_SYM);
    if (loaded && answer && Call(HashVal(answer))==59) checks|=2;
  }
  "Local extern %X DONE\n",checks;
}

AOTLocalExternBuild;
