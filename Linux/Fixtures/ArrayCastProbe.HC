// Postfix array casts from Terry A. Davis's Compiler/PrsExp.HC and PrsVar.HC,
// TempleOS c26482bb6ad3f80106d28504ec5db3c6a360732c.
public I64i _ArrayCastProbe()
{
  U16i grid[6];
  grid[0]=10;
  grid[1]=21;
  grid[4]=42;
  U64i addr=&grid[0];
  U64i word=0x002A0015000A0000;
  I64i result=0;
  if ((addr)(U16i[2][3])[1][1]==42)
    result|=1;
  if ((addr)(U16i[2][3])[0][1]==21)
    result|=2;
  if ((addr)(U16i[2][3])[0][0]==10)
    result|=4;
  if (word(U16i[4])[3]==42)
    result|=8;
  (addr)(U16i[2][3])[1][1]=12;
  if (grid[4]==12)
    result|=16;
  return result;
}
