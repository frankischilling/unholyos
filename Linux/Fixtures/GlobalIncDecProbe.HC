// Terry A. Davis's Compiler/BackB.HC keeps discarded updates in memory.
I64 gi_count,gi_saved;
I8 gi_bytes[3];
U16 gi_word;

I64 GlobalIncDec()
{
  static I64 value;
  I64 bits=0,old,fresh;
  gi_count=4;
  SetRAX(0x1234);
  gi_count++;
  if (GetRAX==0x1234 && gi_count==5) bits|=1;
  value=17;
  SetRAX(0x5678);
  --value;
  if (GetRAX==0x5678 && value==16) bits|=2;
  gi_bytes[1]=127;
  SetRAX(0x77);
  ++gi_bytes[1];
  if (GetRAX==0x77 && gi_bytes[1]==-128) bits|=4;
  gi_word=0;
  SetRAX(0x55);
  gi_word--;
  if (GetRAX==0x55 && gi_word==65535) bits|=8;
  old=gi_bytes[1]--;
  fresh=++gi_bytes[1];
  if (old==-128 && fresh==-128 && gi_bytes[1]==-128) bits|=16;
  old=gi_word++;
  fresh=--gi_word;
  if (old==65535 && fresh==65535 && gi_word==65535) bits|=32;
  gi_count=-1;
  asm { STC }
  gi_count++;
  if (GetRFlags&0x8C1==0x41 && !gi_count) bits|=64;
  return bits;
}

{
  for (gi_count=0;gi_count<5;gi_count++)
    SetRAX(0x5A);
  gi_saved=GetRAX;
}
"Global inc-dec %X DONE\n",GlobalIncDec|((gi_saved==0x5A)<<7);
