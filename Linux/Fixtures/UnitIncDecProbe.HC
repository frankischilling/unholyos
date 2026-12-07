I64 UnitCarry64(I64 noreg x)
{
  I64 up,down;
  asm { STC }
  x++;
  up=GetRFlags&0x8C1;
  asm { CLC }
  --x;
  down=GetRFlags&0x8C1;
  return up<<12|down;
}

I64 UnitCarryByte(I8 noreg x)
{
  I64 up,down;
  asm { STC }
  ++x;
  up=GetRFlags&0x8C1;
  asm { CLC }
  x--;
  down=GetRFlags&0x8C1;
  return up<<12|down;
}

I64 UnitDiscard(I64 noreg x)
{
  SetRAX(0x5A);
  x++;
  return GetRAX;
}

I64 UnitNarrow()
{
  I8 noreg x=127;
  I64 old=x++,peak=x,fresh=--x;
  return old<<16|(peak&255)<<8|fresh;
}

I64 unit_visits=0;
I8 *UnitPointer(I8 *p)
{
  unit_visits++;
  return p;
}

I64 UnitIndirect(I8 *p)
{
  unit_visits=0;
  I64 old=(*UnitPointer(p))++;
  I64 middle=--*UnitPointer(p),fresh=--(*UnitPointer(p));
  return unit_visits<<24|(old&255)<<16|(middle&255)<<8|(fresh&255);
}

I64 UnitRegister(I64 reg x)
{
  I64 old=x++,fresh=--x;
  x++;
  ++x;
  return old<<16|fresh<<8|x;
}

I64 UnitPointerStride(U8 *byte,I64 *quad)
{
  U8 *old_byte=byte++;
  I64 *old_quad=quad++;
  return (quad(I64)-old_quad(I64))<<8|(byte(I64)-old_byte(I64));
}

I64 UnitPrefixStep(I8 *p) {return --*p;}
I64 UnitPrefixValue(I8 *p) {return --(*p);}
I64 UnitPrefixForward(I8 *p) {return ++*p;}
I64 UnitPrefixPointer(I8 *p) {return --*(p);}
I64 UnitPrefixPost(I8 *p) {return --*p++;}

I64 UnitPrefixShapes()
{
  I8 a[3];
  I64 checks=0;
  a[0]=11;a[1]=22;a[2]=33;
  if (UnitPrefixStep(a+1)==11 && a[1]==22) checks|=1;
  if (UnitPrefixValue(a+1)==21 && a[1]==21) checks|=2;
  a[1]=22;
  if (UnitPrefixForward(a+1)==33 && a[1]==22 && a[2]==33) checks|=4;
  if (UnitPrefixPointer(a+1)==11 && a[1]==22) checks|=8;
  if (UnitPrefixPost(a+1)==22 && a[1]==22) checks|=16;
  return checks;
}

U0 UnitIncDecProbe()
{
  I8 noreg value=127;
  "Unit inc-dec %X %X %X\n",UnitCarry64(-1),UnitCarry64(I64_MAX),UnitDiscard(99);
  "Unit inc-dec %X %X %X\n",UnitCarryByte(127),UnitNarrow,UnitIndirect(&value);
  "Unit inc-dec %X %X %X\n",UnitRegister(5),UnitPointerStride(NULL,NULL),value;
  "Unit prefix %X DONE\n",UnitPrefixShapes;
}

UnitIncDecProbe;
