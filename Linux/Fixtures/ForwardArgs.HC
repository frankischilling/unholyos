// Exercise the startup compiler with the same declaration order as
// ExternFrameProbe.HC. The first header determines argument cleanup.
noargpop extern I64 FaCaller(I64 x);
extern I64 FaFixed(I64 x);
argpop extern I64 FaSpread(I64 x,...);

I64 FaBefore()
{
  I64 noreg start,noreg finish,noreg val,noreg bits=0;
  asm { MOV U64 &start[RBP],RSP }
  val=FaCaller(40);
  asm {
    MOV U64 &finish[RBP],RSP
    MOV RSP,U64 &start[RBP]
  }
  if (start==finish && val==42) bits|=1;
  val=FaFixed(39);
  asm {
    MOV U64 &finish[RBP],RSP
    MOV RSP,U64 &start[RBP]
  }
  if (start==finish && val==42) bits|=2;
  val=FaSpread(40,3,4);
  asm {
    MOV U64 &finish[RBP],RSP
    MOV RSP,U64 &start[RBP]
  }
  if (start==finish && val==42) bits|=4;
  return bits;
}

extern I64 FaCaller(I64 x);
I64 FaCaller(I64 x) {return x+2;}
noargpop I64 FaFixed(I64 x) {return x+3;}

// Return x+argc and drop all the trailing words, as a variadic argpop
// routine must do itself. The normal RET1 only knows the fixed count.
I64 FaSpread(I64 noreg x,noreg ...)
{
  asm {
    MOV RAX,U64 &x[RBP]
    MOV RDX,U64 &argc[RBP]
    ADD RAX,RDX
    LEAVE
    POP RCX
    LEA RSP,16[RSP+RDX*8]
    PUSH RCX
    RET
  }
  return argv[0];
}

argpop I64 (*fa_ptr)(I64,...);

I64 FaAfter()
{
  I64 noreg start,noreg finish,noreg val,noreg bits=0;
  fa_ptr=&FaSpread;
  asm { MOV U64 &start[RBP],RSP }
  val=FaSpread(39,3,4,5);
  asm {
    MOV U64 &finish[RBP],RSP
    MOV RSP,U64 &start[RBP]
  }
  if (start==finish && val==42) bits|=1;
  val=fa_ptr(42);
  asm {
    MOV U64 &finish[RBP],RSP
    MOV RSP,U64 &start[RBP]
  }
  if (start==finish && val==42) bits|=2;
  return bits;
}

I64 FaSize(I64 base,...)
{
  return sizeof(argc)*10000+sizeof(argv)+base+argc+argv[0];
}

"Forward arguments %X %X %d\n",FaBefore,FaAfter,FaSize(14,11);
