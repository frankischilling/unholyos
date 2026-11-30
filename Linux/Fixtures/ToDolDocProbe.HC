Bool ToDolDocBytes(U8 *filename,U8 *expected)
{
  U8 *data;
  I64 size;
  Bool equal;
  data=FileRead(filename,&size);
  equal=data && size==StrLen(expected) && !MemCmp(data,expected,size);
  Free(data);
  return equal;
}

U0 ToDolDocProbe()
{
  U8 *root="B:/ToDolDoc/A.TXT",*sub="B:/ToDolDoc/Sub/A.TXT.Z",
     *skip="B:/ToDolDoc/Sub/A.BIN",*cwd,*after;
  U8 *text="$$RED$$; one$$$$\tvalue\n";
  U8 *once="$$$$RED$$$$; one$$$$$$$$\tvalue\n";
  U8 *twice="$$$$$$$$RED$$$$$$$$; one$$$$$$$$$$$$$$$$\tvalue\n";
  I64 bits=0,len=StrLen(text);

  cwd=DirCur;
  if (DirMk("B:/ToDolDoc") && DirMk("B:/ToDolDoc/Sub") &&
      FileWrite(root,text,len) && FileWrite(sub,text,len) &&
      FileWrite(skip,text,len)) {
    ToDolDoc("B:/ToDolDoc/*.TXT*","-r");
    if (ToDolDocBytes(root,once))
      bits|=1;
    if (ToDolDocBytes(sub,text))
      bits|=2;

    ToDolDoc("B:/ToDolDoc/*.TXT*");
    if (ToDolDocBytes(root,twice))
      bits|=4;
    if (ToDolDocBytes(sub,once))
      bits|=8;
    if (ToDolDocBytes(skip,text))
      bits|=16;
    after=DirCur;
    if (!StrCmp(cwd,after))
      bits|=32;
    Free(after);
  }
  Free(cwd);
  "ToDolDoc checks %X\n",bits;
}

ToDolDocProbe;
