// HexHead.HC
// Prints the first 64 bytes of a file in hexadecimal.

U0 HexHead(U8 *path)
{
  I64 size,i,limit;
  U8 *data=FileRead(path,&size);

  if (!data) {
    "Unable to read file\n";
    return;
  }
  if (!size)
    "Empty file\n";
  limit=MinI64(size,64);
  for (i=0;i<limit;i++) {
    if (!(i%16))
      "%04X",i;
    " %02X",data[i];
    if (i%16==15 || i+1==limit)
      "\n";
  }
  Free(data);
}
