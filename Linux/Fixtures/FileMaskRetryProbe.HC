U0 FileMaskRetryMeasure(U8 *path,I64 count,U8 *tag)
{
  U8 *last=path+StrLen(path)-1;
  I64 i,matches=0;
  F64 start=tS;
  for (i=0;i<count;i++) {
    if (i&1)
      *last='D';
    else
      *last='X';
    matches+=FilesFindMatch(path,"*/Report.TXT;*/Report.DD;!*/Skip.DD",
          FUF_JUST_DD);
  }
  "File masks %s %d %d DONE\n",tag,matches,ToI64((tS-start)*1000000);
}

U0 FileMaskRetryProbe()
{
  U8 *path=MAlloc(1024);
  StrCpy(path,"B:/FILES/");
  MemSet(path+9,'A',32);
  StrCpy(path+41,"/Report.DD");
  FileMaskRetryMeasure(path,8192,"short");
  MemSet(path,'A',960);
  StrCpy(path+960,"/Report.DD");
  FileMaskRetryMeasure(path,128,"long");
  Free(path);
}

U0 FileTemplatesMake()
{
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  bd->max_blk=511;
  BlkDevAdd(bd,,FALSE,TRUE);
  DirMk("B:/FILES");
  DirMk("B:/FILES/SUB");
  FileWrite("B:/FILES/Alpha.DD","One\nTwo\n",8);
  FileWrite("B:/FILES/SUB/Beta.DD.Z","Three\n",6);
  FileWrite("B:/FILES/SUB/Skip.TXT","Skip\n",5);
  "Template files ready %d\n",6*7;
}

Bool FileTemplateBytes(U8 *name,U8 *expected,I64 length)
{
  I64 size;
  U8 *data=FileRead(name,&size);
  Bool okay=data && size==length && !MemCmp(data,expected,length);
  Free(data);
  return okay;
}

U0 FileTemplatesCheck()
{
  "Saved templates %d %d %d\n",
        FileTemplateBytes("B:/FILES/Alpha.DD","One\nTwo\n",8),
        FileTemplateBytes("B:/FILES/SUB/Beta.DD.Z","Three\n",6),
        FileTemplateBytes("B:/FILES/SUB/Skip.TXT","Skip\n",5);
}

FileMaskRetryProbe;
