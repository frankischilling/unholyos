// Run unchanged under both compilers. Register effects and overlapping
// stores are visible even when the intrinsic returns U0.
#assert sizeof(CIntermediateStruct)==16
#assert offset(CIntermediateStruct.fpop)==3
#assert offset(CIntermediateStruct.not_const)==4
#assert offset(CIntermediateStruct.pad)==5
#assert offset(CIntermediateStruct.name)==8
#assert sizeof(COptReg)==16
#assert offset(COptReg.offset)==0
#assert offset(COptReg.m)==8
#assert REGG_CLOBBERED==0x13F
#assert REGG_STK_TMP==0x200
#assert MDG_REG_DISP_SIB==0x1C00
#assert IC_BR_NOT_EQU2==0x90
#assert IC_ABS_ADDR==0xD
#assert IC_ICS_NUM==0xB9
#assert ICF_DONT_RESTORE==0x100000000
#assert CCF_PAREN==0x2000000000
#assert PREC_UNARY_PRE==0xC
#assert AKW_BINFILE==88

_intern IC_QUE_INIT U0 IntrinsicInit(CQue *q);
_intern IC_MIN_I64 I64 IntrinsicMin(I64 a,I64 b);
_intern IC_SWAP_I64 U0 IntrinsicExchange(I64 *a,I64 *b);
_intern IC_SQR_U64 U64 IntrinsicSquare(U64 n);
_intern IC_MOD_U64 U64 IntrinsicDivide(U64 *q,U64 d);
_intern IC_STRLEN I64 IntrinsicLength(U8 *s);

U8 *IntrinsicIP()
{
  return $$;
}

Bool IntrinsicDeclarations(I64 n)
{
  I64 a=n,b=17;
  U64 q=IntrinsicSquare(n);
  CQue head;
  U8 *ip=IntrinsicIP;
  IntrinsicInit(&head);
  IntrinsicExchange(&a,&b);
  return a==17 && b==n && head.next==&head && head.last==&head &&
         IntrinsicMin(-n,a)==-n && IntrinsicDivide(&q,10)==9 &&
         q==16 && IntrinsicLength("IC_RIP")==6 &&
         ip[0](U16)==0xB848 && ip[2](U64)==ip;
}

I64 IntrinsicQueue(CQue reg R10 *head,CQue reg R11 *a,CQue reg R14 *b)
{
  I64 reg R15 bits=0;
  SetRAX(17);
  QueInit(head);
  if (GetRAX==17 && head->next==head && head->last==head) bits|=1;
  SetRAX(23);
  QueIns(a,head);
  if (GetRAX==23 && head->next==a && head->last==a) bits|=2;
  SetRAX(35);
  QueInsRev(b,a);
  if (GetRAX==35 && head->next==b && b->last==head &&
      b->next==a && a->last==b && a->next==head) bits|=4;
  SetRAX(42);
  QueRem(b);
  if (GetRAX==42 && head->next==a && a->last==head &&
      b->next==a && b->last==head) bits|=8;
  QueRem(a);
  return bits;
}

U0 IntrinsicSwap(U32 reg R10 *a,U32 reg R11 *b)
{
  SwapU32(a,b);
}

U64 IntrinsicMod(U64 reg R14 *p,U64 reg R15 divisor)
{
  return ModU64(p,divisor);
}

U64 IntrinsicFrame(U64 noreg *p,U64 noreg divisor)
{
  return ModU64(p,divisor);
}

I64 IntrinsicLimit(I64 reg R14 a,I64 reg R15 b)
{
  return MinI64(a,b)+MaxI64(a,b)+MinU64(a,b)-MaxU64(a,b);
}

I64 IntrinsicLeaf(I64 noreg a)
{
  return a+1;
}

I64 IntrinsicDirect(I64 noreg a,I64 noreg b)
{
  return (a^5)+IntrinsicLeaf(b);
}

I64 IntrinsicClobber(I64 noreg value)
{
  asm { MOV R9,0x1122334455667788 }
  return value+1;
}

I64 IntrinsicRelay(I64 noreg value)
{
  return IntrinsicClobber(value);
}

I64 IntrinsicOuter(I64 noreg a,I64 noreg b)
{
  return (a^5)+IntrinsicRelay(b);
}

I64 IntrinsicNested(I64 noreg a,I64 noreg b)
{
  return (a^5)+IntrinsicLeaf(IntrinsicClobber(b));
}

I64 IntrinsicTree(I64 noreg n)
{
  return (n^5)+IntrinsicLeaf(n);
}

I64 IntrinsicTreeRelay(I64 noreg n)
{
  return IntrinsicTree(n);
}

I64 IntrinsicTreeCaller(I64 noreg a,I64 noreg b)
{
  return (a^5)+IntrinsicTreeRelay(b);
}

I64 intrinsic_order;

I64 IntrinsicMark(I64 x)
{
  intrinsic_order=10*intrinsic_order+x;
  return x;
}

I64 IntrinsicZero()
{
  return GetRBP;
}

I64 IntrinsicOne(I64 noreg a)
{
  if (a!=1) return 0;
  return GetRBP;
}

I64 IntrinsicTwo(I64 noreg a,I64 noreg b)
{
  if (a!=1 || b!=2) return 0;
  return GetRBP;
}

I64 IntrinsicMany(I64 base,...)
{
  if (base!=10 || argc!=2 || argv[0]!=20 || argv[1]!=30) return 0;
  return GetRBP;
}

Bool IntrinsicStack()
{
  I64 noreg (*f)(I64 n);
  I64 noreg top,zero,one,two,indir,many,after;
  f=&IntrinsicOne;
  top=GetRSP;
  zero=IntrinsicZero;
  one=IntrinsicOne(1);
  two=IntrinsicTwo(1,2);
  indir=f(1);
  many=IntrinsicMany(10,20,30);
  after=GetRSP;
  return top-zero==16 && top-one==24 && top-two==32 &&
         top-indir==32 && top-many==48 && top==after;
}

U0 IntrinsicProbe()
{
  CQue head,a,b;
  U64 data=0x5544332211,q=0xF00000000000000B;
  I64 bits=IntrinsicQueue(&head,&a,&b);
  IntrinsicSwap(&data,(&data)(U8 *)+1);
  if (data==0x4433221122) bits|=0x10;
  if (IntrinsicMod(&q,0x100000000)==11 && q==0xF0000000 &&
      IntrinsicFrame(&q,0x10000001)==0xFFFFFF2 && q==14) bits|=0x20;
  if (IntrinsicLimit(-7,4)==8 && IntrinsicLimit(19,-3)==38 &&
      IntrinsicLimit(3,9)==6) bits|=0x40;
  if (IntrinsicDirect(13,7)==16 && IntrinsicOuter(13,7)==0x1122334455667790 &&
      IntrinsicNested(13,7)==0x1122334455667791) bits|=0x80;
  intrinsic_order=0;
  if (MinI64(IntrinsicMark(1),IntrinsicMark(2))==1 &&
      intrinsic_order==21) bits|=0x100;
  if (IntrinsicTreeCaller(13,7)==18 && IntrinsicTreeCaller(5,0)==6)
    bits|=0x200;
  if (IntrinsicDeclarations(13)) bits|=0x400;
  if (IntrinsicStack) bits|=0x800;
  "Intrinsic %X %X DONE\n",bits,data;
}

IntrinsicProbe;
