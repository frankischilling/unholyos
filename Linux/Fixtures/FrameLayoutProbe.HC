U0 FrameLayoutEmpty()
{
}

I64 FrameLayoutByte()
{
  U8 noreg value;
  asm {MOV RAX,RBP; SUB RAX,RSP};
  return GetRAX;
}

I64 FrameLayoutShort()
{
  U8 noreg buf[120];
  asm {MOV RAX,RBP; SUB RAX,RSP};
  return GetRAX;
}

I64 FrameLayoutWide()
{
  U8 noreg buf[121];
  asm {MOV RAX,RBP; SUB RAX,RSP};
  return GetRAX;
}

I64 FrameLayoutLarge()
{
  U8 noreg buf[32769];
  asm {MOV RAX,RBP; SUB RAX,RSP};
  return GetRAX;
}

I64 FrameLayoutCarry()
{
  U8 noreg value;
  return GetRFlags&1;
}

I64 FrameLayoutCall()
{
  U8 noreg value=13;
  return value+MemCmp("frame","frame",5);
}

U0 FrameLayoutProbe()
{
  U8 *empty=&FrameLayoutEmpty,*wide=&FrameLayoutWide;
  CHashFun *byte_fun=HashFind("FrameLayoutByte",Fs->hash_table,HTT_FUN);
  "Frame layout %d %d %d %d\n",
      FrameLayoutByte,FrameLayoutShort,FrameLayoutWide,FrameLayoutLarge;
  "Frame flags %d %d\n",FrameLayoutCarry,FrameLayoutCall;
  "Frame code %X %X %X\n",empty(U32 *)[0],empty(U16 *)[2],wide(U32 *)[1];
  if (byte_fun && byte_fun->exe_addr==&FrameLayoutByte)
    "Frame metadata %d %d\n",byte_fun->size,MemberFind("value",byte_fun)->offset;
  "Frame DONE\n";
}

FrameLayoutProbe;
