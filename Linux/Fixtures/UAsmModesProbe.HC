// Check the live search and mode tests in Terry A. Davis's Compiler/UAsm.HC.
CInst *UAFind(U8 *rip,I64 opsize,I64 seg_size)
{
  CInst *(*find)(U8 *code,I64 size,I64 mode);
  find=HashVal(HashFind("InstEntryFind",Fs->hash_table,HTT_EXPORT_SYS_SYM));
  return (*find)(rip,opsize,seg_size);
}

Bool UAMidpoint(CInst **table,I64 count,I64 mode)
{
  U8 code[16];
  I64 mid=(count-1)>>1;
  CInst *save=table[mid],entry,*found;
  MemSet(code,0,sizeof(code));
  code[0]=0xC3;
  MemCpy(&entry,UAFind(code,32,mode),sizeof(CInst));
  table[mid]=&entry;
  found=UAFind(code,32,mode);
  table[mid]=save;
  return found==&entry;
}

U0 UAModeCalls(U8 *code)
{
  U(code,0,16);
  Un(code,0,16);
}

U0 UAsmModesProbe()
{
  U8 code[32],buf[1024],*rip,*save;
  CDoc *old=Fs->put_doc,*doc=DocNew;
  Bool raw=Raw(FALSE);
  I64 bits=0,mode=0x100000040;
  CInst *entry;
  MemSet(code,0,sizeof(code));
  if (UAMidpoint(uasm.table_16_32,uasm.table_16_32_entries,32)) bits|=1;
  if (UAMidpoint(uasm.table_64,uasm.table_64_entries,64)) bits|=2;
  code[0]=0x48;
  code[1]=0x8B;
  code[2]=0x18;
  rip=code;
  Ui(buf,&rip,0,,TRUE);
  if (rip==code+1 && !StrCmp(buf,"DEC\tU32 EAX\n")) bits|=4;
  rip=code+1;
  Ui(buf,&rip,mode,,TRUE);
  if (rip==code+3 && !StrCmp(buf,"MOV\tU32 EBX,U32 [RAX]\n")) bits|=8;
  rip=code;
  Ui(buf,&rip,mode,,TRUE);
  if (rip==code+1 && !StrCmp(buf,"DEC\tU32 EAX\n")) bits|=16;
  entry=UAFind(code+1,32,32);
  if (UAFind(code+1,0x100000010,32)==entry) bits|=32;
  if (doc) {
    doc->flags|=DOCF_NO_CURSOR;
    Fs->put_doc=doc;
    if (U(code,1,mode)==code+1 && Un(code,3,mode)==2) bits|=64;
    DocClear(doc);
    UAModeCalls(code);
    Fs->put_doc=old;
    save=DocSave(doc);
    if (save && StrMatch("UAModeCalls",save) && StrMatch("UAsmModesProbe",save) &&
        StrMatch("16-bit unassembly is not well supported.",save)) bits|=128;
    Free(save);
    DocDel(doc);
  }
  Raw(raw);
  "UAsm modes %X DONE\n",bits;
}
UAsmModesProbe;
