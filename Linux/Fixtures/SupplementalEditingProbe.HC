U0 SESortProbe()
{
  I64 len,i;
  U64 hash=0;
  U8 *buf,*src="#help_index \"Z\"\nextern I64 Zebra();\nextern I64 Apple();\n"
    "#help_index \"A\"\nextern U0 Y();\nextern U0 B();\n";
  U8 *expected="#help_index \"A\"\nextern U0 B();\nextern U0 Y();\n\n"
    "#help_index \"Z\"\nextern I64 Apple();\nextern I64 Zebra();\n";
  FileWrite("B:/Sort.HH",src,StrLen(src));
  SortHeader("B:/Sort.HH");
  buf=FileRead("B:/Sort.HH",&len);
  for (i=0;i<len;i++)
    hash=hash*31+buf[i];
  "%s\n        SE SORT %d %d %X DONE\n",buf,
    len==StrLen(expected)&&!MemCmp(buf,expected,len),len,hash;
  Free(buf);
}
SESortProbe;
