// OptPass5 and OptPass6 in Terry A. Davis's TempleOS remove a folded
// operand before counting stack slots. Inline assembly makes R9 visible.
I64 FCWord=7;
I8 FCByte=-7;

I64 FCWrite(I64 noreg x)
{
  asm { MOV R9,0x1337 }
  return x+1;
}

I64 FCChange(I64 noreg x)
{
  FCWord=0x109;
  return FCWrite(x);
}

I64 FCOr(I64 noreg x) { return 7|FCWrite(x); }
I64 FCXor(I64 noreg x) { return 7^FCWrite(x); }
I64 FCAnd(I64 noreg x) { return 7&FCWrite(x); }
I64 FCWide(I64 noreg x) { return 0x123456789^FCWrite(x); }
I64 FCProduct(I64 noreg x) { return FCWrite(x)*0x123456789; }
I64 FCSub(I64 noreg x) { return 7-FCWrite(x); }
I64 FCDiv(I64 noreg x) { return 7/FCWrite(x); }
I64 FCMod(I64 noreg x) { return 7%FCWrite(x); }
I64 FCShift(I64 noreg x) { return 7<<FCWrite(x); }
I64 FCLess(I64 noreg x) { return 7<FCWrite(x); }
I64 FCAddByte(I64 noreg x) { return FCWrite(x)+FCByte; }
I64 FCAddWord(I64 noreg x) { return FCWrite(x)+FCWord; }
I64 FCCast(I64 noreg x) { return FCWord(U8)-FCChange(x); }
I64 FCFrame(I64 noreg x) { return (x+1)+x(U8); }
I64 FCNested(I64 noreg x) { return (x^5)^FCXor(x); }
I64 FCBoth(I64 noreg x) { return FCWrite(x)+FCWrite(x); }

Bool FCMask(U8 *name,I64 expected=0x13F)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  return f && f->used_reg_mask==expected && f->clobbered_reg_mask==expected;
}

U0 FoldedCallProbe()
{
  I64 bits=0;
  if (FCOr(2)==7 && FCMask("FCOr")) bits|=1;
  if (FCXor(2)==4 && FCMask("FCXor")) bits|=2;
  if (FCAnd(2)==3 && FCMask("FCAnd")) bits|=4;
  if (FCWide(2)==0x12345678A && FCMask("FCWide")) bits|=8;
  if (FCProduct(2)==0x369D0369B && FCMask("FCProduct")) bits|=0x10;
  if (FCSub(2)==4 && FCMask("FCSub")) bits|=0x20;
  if (FCDiv(2)==2 && FCMask("FCDiv")) bits|=0x40;
  if (FCMod(2)==1 && FCMask("FCMod")) bits|=0x80;
  if (FCShift(2)==56 && FCMask("FCShift")) bits|=0x100;
  if (!FCLess(2) && FCLess(7) && FCMask("FCLess")) bits|=0x200;
  if (FCAddByte(2)==-4 && FCMask("FCAddByte")) bits|=0x400;
  if (FCAddWord(2)==10 && FCMask("FCAddWord")) bits|=0x800;
  if (FCCast(2)==6 && FCWord==0x109 && FCMask("FCCast")) bits|=0x1000;
  if (FCFrame(258)==261 && FCMask("FCFrame")) bits|=0x2000;
  if (FCNested(2)==0x1333 && FCMask("FCNested",0x33F)) bits|=0x4000;
  if (FCBoth(2)==0x133A && FCMask("FCBoth",0x33F)) bits|=0x8000;
  "Folded calls %X DONE\n",bits;
}

FoldedCallProbe;
