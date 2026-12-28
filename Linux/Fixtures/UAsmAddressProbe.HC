// Compare addressing modes and the two listing lines in Terry A. Davis's Ui.
U64 UAAddresses(U8 *code,I64 mode)
{
  U8 buf[1024],*rip,*op,*s;
  I64 k,i,j;
  U64 hash=1;
  for (k=0;k<6;k++)
    for (i=0;i<256;i++)
      for (j=0;j<4;j++) {
        MemSet(code,0,32);
        op=code;
        if (k&1) *op++=0x67;
        if (k&2) *op++=0x66;
        if (k>=4) {
          *op++=0x64;
          *op++=0x36;
        }
        if (mode==64 && k>=2)
          *op++=0x40+k*3;
        switch (j) {
          case 0: *op++=0x8B;break;
          case 1: *op++=0x88;break;
          case 2: *op++=0xC7;break;
          case 3: *op++=0x0F;*op++=0xB6;break;
        }
        *op++=i;
        if (i&7==4)
          *op++=i*73+37;
        op[0]=0x87;
        op[1]=0x65;
        op[2]=0x43;
        op[3]=0x21;
        op[4]=0x32;
        op[5]=0x33;
        rip=code;
        Ui(buf,&rip,mode,,TRUE);
        hash=hash*131+(rip-code);
        for (s=buf;*s;s++) {
          // Retain the target relative to the end of the instruction.
          if (*s=='[' && mode==64 && i&0xC7==5) {
            hash=hash*131+Str2I64(s+1,16,&s)-rip(I64);
            if (*s!=']') return 0;
          }
          hash=hash*131+*s;
        }
      }
  return hash;
}

U0 UAsmAddressProbe()
{
  CHashTable table,*old=Fs->hash_table;
  CHashFun first,second;
  CHashExport label;
  CHash *head=&first;
  U8 *code=CAlloc(32,Fs->code_heap),*rip,buf[1024],*tail;
  I64 dst,bits=0;
  U64 a,b,c;
  Bool raw;
  MemSet(&table,0,sizeof(CHashTable));
  MemSet(&first,0,sizeof(CHashFun));
  MemSet(&second,0,sizeof(CHashFun));
  MemSet(&label,0,sizeof(CHashExport));
  table.next=old;
  table.body=&head;
  // A lowercase export can still lose to a function at the same address.
  first.next=&label;
  label.str="Other";
  label.type=HTT_EXPORT_SYS_SYM;
  label.val=code+6;
  label.next=&second;
  first.type=second.type=HTT_FUN;
  first.str="First%%";
  second.str="Second%%";
  first.exe_addr=code;
  second.exe_addr=code+6;
  code[0]=0x48;
  code[1]=0xB8;
  raw=Raw(FALSE);
  Fs->hash_table=&table;
  rip=code;
  Ui(buf,&rip,64,&dst);
  if (rip==code+10 && dst==-1 && StrMatch("&First%%+0x0000 48B800000000 MOV",buf) &&
      StrMatch("&Second%+0x0000 00000000    \n",buf))
    bits|=1;
  second.str="Second%d";
  MemSet(buf,0,sizeof(buf));
  rip=code;
  dst=123;
  try {
    Ui(buf,&rip,64,&dst);
  } catch {
    if (Fs->except_ch=='StrPrint' && rip==code && dst==-1 &&
        StrMatch("&First%%+0x0000",buf) && (tail=StrMatch("\n",buf)) &&
        !StrCmp(tail+1,"        &Second"))
      bits|=2;
    Fs->catch_except=TRUE;
  }
  rip=code;
  Ui(buf,&rip,64,&dst,TRUE);
  if (rip==code+10 && !StrCmp(buf,"MOV\tU64 RAX,I64 0000000000000000\n"))
    bits|=4;
  code[0]=0xC3;
  rip=code;
  Ui(buf,&rip);
  if (rip==code+1 && StrMatch("C3           RET\n",buf))
    bits|=8;
  // The jump target is known before CatPrint reads the second line.
  code[0]=0x64;
  code[1]=0x65;
  code[2]=0xE9;
  *(code+3)(I32 *)=-7;
  rip=code;
  try {
    Ui(buf,&rip,64,&dst);
  } catch {
    if (Fs->except_ch=='StrPrint' && rip==code && dst==code)
      bits|=16;
    Fs->catch_except=TRUE;
  }
  first.str="First";
  second.str="Second";
  a=UAAddresses(code,16);
  b=UAAddresses(code,32);
  c=UAAddresses(code,64);
  Fs->hash_table=old;
  Raw(raw);
  Free(code);
  "Ui address %X %016X %016X %016X DONE\n",bits,a,b,c;
}
UAsmAddressProbe;
