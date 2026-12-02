// Public processor services from Terry A. Davis's Kernel/KernelB.HH.
asm {
_PROCESSOR_TEST_PORT_BYTES::
  REP_OUTSB
  RET
  REP_INSB
  RET
  REP_OUTSW
  RET
  REP_OUTSD
  RET
_PROCESSOR_TEST_MSR::
  MOV ECX,0x174
  RDMSR
  SHL RDX,32
  OR RAX,RDX
  RET
}
_extern _PROCESSOR_TEST_PORT_BYTES U0 ProbePortBytes();
_extern _PROCESSOR_TEST_MSR I64 ProbeSysEnterCS();

I64 ProcessorRepIO()
{
  I64 checks=0,flags=GetRFlags,old;
  U8 bytes[4];
  U16 words[4];
  U32 dwords[4];
  bytes[0]=0x51; bytes[1]=0x82; bytes[2]=0; bytes[3]=0xDB;
  words[0]=2; words[1]=5; words[2]=0; words[3]=0xACE0;
  dwords[0]=0x80000000; dwords[1]=0x80000008; dwords[2]=0; dwords[3]=0x76543210;
  CLI
  // COM1 scratch, VGA extension index and PCI configuration address.
  old=InU8(0x3FF);
  OutU8(0x3FF,0x82);
  RepInU8(bytes+1,2,0x3FF);
  OutU8(0x3FF,old);
  if (bytes[0]==0x51 && bytes[1]==0x82 && bytes[2]==0x82 && bytes[3]==0xDB)
    checks|=256;
  old=InU16(0x1CE);
  RepOutU16(words,2,0x1CE);
  RepOutU16(words,0,0x1CE);
  RepInU16(words+1,2,0x1CE);
  OutU16(0x1CE,old);
  if (words[0]==2 && words[1]==5 && words[2]==5 && words[3]==0xACE0)
    checks|=512;
  old=InU32(0xCF8);
  RepOutU32(dwords,2,0xCF8);
  RepOutU32(dwords,0,0xCF8);
  RepInU32(dwords+1,2,0xCF8);
  OutU32(0xCF8,old);
  if (dwords[0]==0x80000000 && dwords[1]==0x80000008 &&
      dwords[2]==0x80000008 && dwords[3]==0x76543210)
    checks|=1024;
  SetRFlags(flags);
  return checks;
}

I64 ProcessorServices()
{
  CRAXRBCRCXRDX ee[3];
  I64 checks=0,flags,old,val;
  U64 word=0xFEDCBA98765432F1;
  U8 *p=&ProbePortBytes;

  MemSet(ee,0xA5,sizeof(ee));
  CPUId(0,&ee[1]);
  if (sizeof(CRAXRBCRCXRDX)==32 && ee[1].rax>=1 &&
      ee[1].rbx==0x68747541 && ee[1].rdx==0x69746E65 && ee[1].rcx==0x444D4163 &&
      ee[0].rdx==0xA5A5A5A5A5A5A5A5 && ee[2].rax==ee[0].rdx)
    checks|=1;
  CPUId(1,&ee[1]);
  if (Bt(&ee[1].rdx,9) && ee[1].rbx.u8[1]*8==sys_cache_line_width &&
      sys_cache_line_width>0)
    checks|=2;

  if (XchgU8(&word,0x81)==0xF1 && word==0xFEDCBA9876543281 &&
      LXchgU8(&word,0xFF)==0x81 && word==0xFEDCBA98765432FF)
    checks|=4;
  if (XchgU16(&word,0x8001)==0x32FF && word==0xFEDCBA9876548001 &&
      LXchgU16(&word,0xFEDC)==0x8001 && word==0xFEDCBA987654FEDC)
    checks|=8;
  if (XchgU32(&word,0x80000001)==0x7654FEDC && word==0xFEDCBA9880000001 &&
      LXchgU32(&word,0x87654321)==0x80000001 && word==0xFEDCBA9887654321)
    checks|=16;
  if (XchgI64(&word,-2)==0xFEDCBA9887654321 && word==-2 &&
      LXchgI64(&word,0x1234567887654321)==-2 && word==0x1234567887654321)
    checks|=32;

  flags=GetRFlags;
  CLI
  old=ProbeSysEnterCS;
  SetMSR(0x174,old^8);
  val=ProbeSysEnterCS;
  SetMSR(0x174,old);
  if (val==(old^8) && ProbeSysEnterCS==old) checks|=64;
  SetRFlags(flags);
  if (&SysHlt==HashVal(HashFind("_SYS_HLT",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    checks|=128;
  if (ClampU64(-1,1,1<<63)==1<<63 && ClampU64(0,1,1<<63)==1 &&
      ClampU64(15,1,20)==15 && ClampU64(3,17,11)==11)
    checks|=2048;
  if (p[0](U16)==0xC300 && p[2](U32)==0xC36C48F3 &&
      p[6](U32)==0xC36FF366 && p[10](U16)==0x6FF3 && p[12]==0xC3)
    checks|=4096;
  return checks|ProcessorRepIO;
}

U0 ProcessorServicesReport()
{
  U8 *p=&RepOutU8;
  I64 i;
  // The port operation follows MOV RCX,[RBP+24] in Kernel/KUtils.HC.
  for (i=0;i<24;i++)
    if (p[i](U32)==0x184D8B48) break;
  "Processor services %X\n",ProcessorServices;
  if (i<24) "Byte output entry %02X %02X DONE\n",p[i+4],p[i+5];
}
ProcessorServicesReport;
