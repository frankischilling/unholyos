// Compile each body for signed and unsigned parameters at all four widths.
// The functions have no external calls, globals or absolute addresses.
U0 CompilerOperands()
{
  static U8 *types[8]={"I8","U8","I16","U16","I32","U32","I64","U64"};
  static U8 *body[12]={
    "return (a+7)*b-c;",
    "I64 d=(a^=b);return d*c+a;",
    "I64 d=(a>>=c);return d*b+a;",
    "if (a<0x100000001 && b!=c) return a-b;return b+c;",
    "I64 d=0;if ((a>>3)^^(b==c)) d=a+b;else d=a^c;return d;",
    "I64 q=a,d=!LBtr(&q,b&63)||b<c;return q^d*c;",
    "I64 q=a;if (Btc(&q,c&63)) return q+c;return q-c;",
    "I64 i=b&3;CDateStruct p[8];p[i].year=c;"
    "I64 d=p[i].year+=a;return d*c+p[i].year;",
    "I8 p[16];I64 i=b&3;p[0]=c;p[1]=b;p[2]=a;p[3]=a+c;"
    "I64 d=(p[i]^=a);return d*c+p[i];",
    "F64 p[2];I64 i=a&1;p[0]=ToF64(a)*0.1;p[1]=ToF64(c)*0.3;"
    "F64 x=(p[i]++)+ToF64(b);return (x+p[0]*c+p[1])(I64);",
    "I64 d=c,i;for(i=0;i<7;i++){if ((a^i)&1) d*=i+b;else d+=a;"
    "if(d>=c) d^=b;}return d;",
    "I64 d=c,i;for(i=0;i<5;i++) d+=a*b+c+i;return d;"
  };
  I64 (*call)(I64,I64,I64),pass,i,j,k,n,t,ticks[9],bytes;
  CHashFun *f;
  U8 *name,*code;
  U64 regs,value,opcodes,first_regs,first_value,first_code;
  Bool old=Option(OPTf_WARN_UNUSED_VAR,OFF),same=TRUE;
  for (pass=0;pass<9;pass++) {
    t=bytes=0;
    regs=value=opcodes=1;
    for (i=0;i<8;i++)
      for (j=0;j<12;j++) {
        name=MStrPrint("OperandTest%d_%d_%d",pass,i,j);
        k=GetTSC;
        ExePrint("I64 %s(%s a,I64 b,I64 c){%s}\n",name,types[i],body[j]);
        t+=GetTSC-k;
        f=HashFind(name,Fs->hash_table,HTT_FUN);
        Free(name);
        if (!f || !(code=call=f->exe_addr) || (n=HashEntrySize(f))<=0) {
          Option(OPTf_WARN_UNUSED_VAR,old);
          "Missing function %d %d %d\n",pass,i,j;
          return;
        }
        bytes+=n;
        regs=regs*131^f->used_reg_mask;
        regs=regs*131^f->clobbered_reg_mask;
        opcodes=opcodes*131^n;
        for (k=0;k<n;k++)
          opcodes=opcodes*131^code[k];
        value=value*131^(*call)(0x8765432187654321,7,12);
        value=value*131^(*call)(0,3,2);
        value=value*131^(*call)(-127,-13,-6);
        value=value*131^(*call)(8031,255,3);
        value=value*131^(*call)(7,1,63);
      }
    ticks[pass]=t;
    if (!pass) {
      first_regs=regs;
      first_value=value;
      first_code=opcodes;
    } else if (regs!=first_regs || value!=first_value || opcodes!=first_code)
      same=FALSE;
  }
  Option(OPTf_WARN_UNUSED_VAR,old);
  for (i=0;i<9;i++)
    "Compiler clocks %d %d\n",i,ticks[i];
  "JIT code %d %X %X DONE\n",bytes,opcodes,regs;
  "JIT values %X %d DONE\n",value,same;
}

CompilerOperands;
