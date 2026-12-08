// TOSB patch types from KernelA.HH.
#define ASM16_ABS_ADDR 20

U0 Asm16AbsoluteCheck(I64 errs)
{
  I64 size,checks=0;
  "Asm16 absolute AOT compile %d\n",errs;
  if (!errs) {
    CBinFile *file=FileRead("B:/Asm16AbsoluteProbe.BIN.Z",&size),*loaded;
    if (file && size>=sizeof(CBinFile)+31) {
      U8 *p=file(U8 *)+sizeof(CBinFile),*patch=file(U8 *)+file->patch_table_offset;
      if (p[0](U64)==0x0003EB815B0000E8 && p[8](U32)==0x0304EBC1 &&
          p[12](U32)==0xAA000F00 && p[16]==0x55) checks|=1;
      if (patch[0]==ASM16_ABS_ADDR && patch[1](U32)==2 && !patch[5] &&
          ((patch[6](U32)==6 && patch[10](U32)==11) ||
           (patch[6](U32)==11 && patch[10](U32)==6))) checks|=2;
      loaded=Load("B:/Asm16AbsoluteProbe.BIN.Z",LDF_NO_ABSS|LDF_SILENT);
      if (loaded && !MemCmp(loaded(U8 *)+sizeof(CBinFile),p,17)) checks|=4;
    }
    Free(file);
  }
  "Asm16 absolute %X DONE\n",checks;
}

U0 AsmForwardCheck(I64 errs)
{
  I64 size,checks=0;
  CHash *call,*inlined;
  "Asm forward AOT compile %d\n",errs;
  if (!errs) {
    CBinFile *file=FileRead("B:/AsmForwardProbe.BIN.Z",&size),*loaded;
    if (file && size>=sizeof(CBinFile)+25) {
      U8 *p=file(U8 *)+sizeof(CBinFile),*patch=file(U8 *)+file->patch_table_offset;
      if (p[0](U64)==0x00100000000DEA66 && p[8](U32)==0x020002E9 &&
          p[12](U16)==0x9000 && p[14]==0xF4) checks|=1;
      if (patch[0]==ASM16_ABS_ADDR && patch[1](U32)==1 && !patch[5] &&
          patch[6](U32)==2) checks|=2;
      loaded=Load("B:/AsmForwardProbe.BIN.Z",LDF_NO_ABSS|LDF_SILENT);
      if (loaded && !MemCmp(loaded(U8 *)+sizeof(CBinFile),p,15)) checks|=4;
      if (loaded) {
        call=HashFind("ASM_FORWARD_CALL",Fs->hash_table,HTT_EXPORT_SYS_SYM);
        inlined=HashFind("AsmForwardInline",Fs->hash_table,HTT_EXPORT_SYS_SYM);
        if (call && Call(HashVal(call))==0x1234) checks|=8;
        if (inlined && Call(HashVal(inlined))==0x5678) checks|=16;
      }
    }
    Free(file);
  }
  "Asm forward %X DONE\n",checks;
}

// Run on a fresh guest with the probe sources on the boot volume.
U0 UAsmAOTRun()
{
  CBlkDev *bd;
  I64 uasm_errs,data_errs,member_errs,directive_errs,word_errs,forward_errs,
      float_errs,call_errs,rip_errs;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1) return;
  }
  uasm_errs=Cmp("::/UAsmProbe.HC",,"B:/UAsmProbe.BIN.Z");
  data_errs=Cmp("::/AsmDataListProbe.HC",,"B:/AsmDataListProbe.BIN.Z");
  member_errs=Cmp("::/AsmMemberOffsetProbe.HC",,"B:/AsmMemberOffsetProbe.BIN.Z");
  directive_errs=Cmp("::/AsmDirectiveProbe.HC",,"B:/AsmDirectiveProbe.BIN.Z");
  word_errs=Cmp("::/Asm16AbsoluteProbe.HC",,"B:/Asm16AbsoluteProbe.BIN.Z");
  forward_errs=Cmp("::/AsmForwardProbe.HC",,"B:/AsmForwardProbe.BIN.Z");
  float_errs=Cmp("::/AsmFloatProbe.HC",,"B:/AsmFloatProbe.BIN.Z");
  call_errs=Cmp("::/AsmCallProbe.HC",,"B:/AsmCallProbe.BIN.Z");
  rip_errs=Cmp("::/RipAddressProbe.HC",,"B:/RipAddressProbe.BIN.Z");
  "UAsm AOT compile %d\n",uasm_errs;
  "UAsm AOT load %d\n",!!Load("B:/UAsmProbe.BIN.Z",LDF_SILENT);
  "Asm data AOT compile %d\n",data_errs;
  "Asm data AOT load %d\n",!!Load("B:/AsmDataListProbe.BIN.Z",LDF_SILENT);
  "Asm members AOT compile %d\n",member_errs;
  "Asm members AOT load %d\n",!!Load("B:/AsmMemberOffsetProbe.BIN.Z",LDF_SILENT);
  "Asm directives AOT compile %d\n",directive_errs;
  "Asm directives AOT load %d\n",!!Load("B:/AsmDirectiveProbe.BIN.Z",LDF_SILENT);
  Asm16AbsoluteCheck(word_errs);
  AsmForwardCheck(forward_errs);
  "Asm float AOT compile %d\n",float_errs;
  "Asm float AOT load %d\n",!!Load("B:/AsmFloatProbe.BIN.Z",LDF_SILENT);
  "Asm calls AOT compile %d\n",call_errs;
  "Asm calls AOT load %d\n",!!Load("B:/AsmCallProbe.BIN.Z",LDF_SILENT);
  "RIP address AOT compile %d\n",rip_errs;
  "RIP address AOT load %d\n",!!Load("B:/RipAddressProbe.BIN.Z",LDF_SILENT);
}

UAsmAOTRun;
