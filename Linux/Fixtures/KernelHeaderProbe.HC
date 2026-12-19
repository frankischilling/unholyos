// Terry A. Davis's Kernel/KernelA.HH and Kernel/BlkDev/FileSysFAT.HC.
asm {
_HEADER_FRAME::
  PUSH RBP
  MOV RBP,RSP
  MOV RAX,U64 SF_ARG1[RBP]
  PUSH_REGS
  XOR EAX,EAX
  POP_REGS
  ADD RAX,U64 SF_ARG2[RBP]
  POP RBP
  RET1 16
}
_extern _HEADER_FRAME I64 HeaderFrame(I64 a,I64 b);

U0 KernelHeaderProbe()
{
  CFAT32DirEntry de;
  CFAT32DirEntryLong ld;
  I64 old=Fs->answer,flags=0;

  DocClear(,TRUE);
  "KH frame %d %s %s\n",HeaderFrame(37,5),Define("SF_RBP"),Define("SF_ARG8");
  "KH tokens %X %X %X %X\n",TK_SHR,TK_MOD_EQU,TK_INS_BIN_SIZE,OC_NOP2;
  "KH masks %X %X %X %X\n",LAPIC_LVT_ERR,IA32_GS_BASE,PRTF_NEG_AUX_FMT_NUM,OPTF_ECHO;
  "KH file %X %X %d %d\n",FUG_FILE_FIND,RS_ATTR_LONG_NAME_MASK,
        FAT32_ENTRIES_PER_BLK,FAT32_ENTRIES_BITS;
  "KH record %d %d %d %d %d %d\n",sizeof(de),offset(CFAT32DirEntry.clus_hi),
        offset(CFAT32DirEntry.size),sizeof(ld),offset(CFAT32DirEntryLong.name2),
        offset(CFAT32DirEntryLong.name3);
  MemSet(&de,0,sizeof(de));
  MemSet(&ld,0,sizeof(ld));
  de.name[10]='X';
  de.clus_lo=0xABCD;
  ld.name1[4]=0x1234;
  ld.name2[5]=0x5678;
  ld.name3[1]=0x9ABC;
  "KH bytes %X %X %X %X %X\n",(&de)(U8 *)[10],*((&de)(U8 *)+26)(U16 *),
        *((&ld)(U8 *)+9)(U16 *),*((&ld)(U8 *)+24)(U16 *),*((&ld)(U8 *)+30)(U16 *);
  Bts(&flags,DOCEf_LINK);
  Bts(&flags,DOCEf_TREE);
  Bts(&flags,DOCf_SEL);
  "KH flags %X %X %d\n",flags,DOCF_NULL_GRAB_SCROLL,FUN_SEG_CACHE_STR_LEN;
  ans=42;
  "KH answer %d ",Fs->answer;
  ansf=3.5;
  "%d\n",Fs->answer==0x400C000000000000;
  Fs->answer=old;
  "KH DONE\n";
}

KernelHeaderProbe;
