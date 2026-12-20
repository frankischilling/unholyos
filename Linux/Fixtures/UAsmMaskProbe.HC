// Operand flags and repeated prefixes in Terry A. Davis's Compiler/UAsm.HC.
U0 UAsmMaskProbe()
{
  U8 code[48],buf[1024],*rip;
  I64 saved=uasm.signed_arg_mask,bits=0,dst=0;
  MemSet(code,0,sizeof(code));
  code[0]=0x48;
  code[1]=0x89;
  code[2]=0x18;
  rip=code;
  uasm.signed_arg_mask=1<<19; // ARGT_RM64
  Ui(buf,&rip,64,&dst,TRUE);
  if (rip==code+3 && dst==-1 && !StrCmp(buf,"MOV\tI64 [RAX],U64 RBX\n"))
    bits|=1;
  code[1]=0x8B;
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (rip==code+3 && !StrCmp(buf,"MOV\tU64 RBX,I64 [RAX]\n"))
    bits|=2;
  code[2]=0xD8;
  rip=code;
  uasm.signed_arg_mask|=1<<15; // ARGT_R64
  Ui(buf,&rip,64,,TRUE);
  uasm.signed_arg_mask=saved;
  if (rip==code+3 && !StrCmp(buf,"MOV\tI64 RBX,I64 RAX\n"))
    bits|=4;

  MemSet(code,0x64,17);
  code[17]=0x48;
  code[18]=0x8B;
  code[19]=0x18;
  rip=code;
  Ui(buf,&rip,64,,TRUE);
  if (rip==code+20 && !StrCmp(buf,"MOV\tU64 RBX,U64 FS:FS:FS:FS:FS:FS:FS:FS:[RAX]\n"))
    bits|=8;
  rip=code;
  Ui(buf,&rip);
  if (rip==code+20 && StrMatch("646464646464",buf) && StrMatch("MOV",buf))
    bits|=16;
  MemSet(code,0x66,16);
  code[16]=0x89;
  code[17]=0xD8;
  rip=code;
  Ui(buf,&rip,32,,TRUE);
  if (rip==code+18 && !StrCmp(buf,"MOV\tU32 EAX,U32 EBX\n"))
    bits|=32;
  "UAsm masks %X DONE\n",bits;
}

UAsmMaskProbe;
