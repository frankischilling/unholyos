// Compare the expanded contents of Terry A. Davis's V5.03 DVD files.
// The two compressed DolDoc files include everything after the text.
Bool OriginalFile(U8 *name,I64 expected_size,U64 expected_hash)
{
  I64 i,size;
  U8 *data=FileRead(name,&size);
  U64 hash=0xCBF29CE484222325;
  if (!data)
    return FALSE;
  for (i=0;i<size;i++)
    hash=(hash^data[i])*0x100000001B3;
  Free(data);
  return size==expected_size && hash==expected_hash;
}

I64 DistributionFiles()
{
  I64 bits=0;
  if (OriginalFile("::/Downloads/Linux/TOSZ",29280,0x9C5B06BA6A84D27D)) bits|=1;
  if (OriginalFile("::/Downloads/Linux/TOSZ.CPP",27948,0x676E3EA76EF43608)) bits|=2;
  if (OriginalFile("::/Downloads/Linux/gw",154,0x67C206985223C22B)) bits|=4;
  if (OriginalFile("::/Downloads/Linux/make_tosz",75,0xCA54BE2AC4CC64AD)) bits|=8;
  if (OriginalFile("::/Downloads/ReadMe.TXT",1101,0xBC334D0F67EE4141)) bits|=16;
  if (OriginalFile("::/Downloads/TemplarLetters/TSheikhs/171207SerialPort.DD.Z",
        855,0xB999EC1292E26738)) bits|=32;
  if (OriginalFile("::/Doc/Boot.DD.Z",5433,0x42091AEBAA7B7C30)) bits|=64;
  return bits;
}

"Distribution files %X DONE\n",DistributionFiles;
