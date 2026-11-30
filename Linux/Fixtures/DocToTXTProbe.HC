Bool DocTXTBytes(U8 *actual,I64 size,U8 *expected)
{
  Bool okay=actual && size==StrLen(expected) &&
      !MemCmp(actual,expected,size);
  Free(actual);
  return okay;
}

Bool DocTXTConvert(U8 *markup,U8 *expected)
{
  CDoc *src=DocNew,*dst;
  I64 size;
  U8 *data;
  Bool okay;
  DocLoad(src,markup,StrLen(markup));
  dst=Doc2TXT(src);
  data=DocSave(dst,&size);
  okay=(dst->flags&(DOCF_PLAIN_TEXT|DOCF_NO_CURSOR))==
      (DOCF_PLAIN_TEXT|DOCF_NO_CURSOR) && dst->cur_entry==&dst->head;
  okay=DocTXTBytes(data,size,expected) && okay;
  DocDel(dst);
  DocDel(src);
  return okay;
}

U0 DocToTXTProbe()
{
  I64 bits=0,size,left=Fs->win_left,right=Fs->win_right;
  CBlkDev *bd;
  U8 *data,*text="$$WW,1$$alpha beta gamma\n";

  if (DocTXTConvert("",""))
    bits|=1;
  if (DocTXTConvert("A\tB\n\nC\n","A       B\n\nC\n"))
    bits|=2;
  if (DocTXTConvert("\xE3\xE9\xE8\xEA\xEC\xE6\x1F\xFE\n",
      "pithetaphiomegainfu .\n"))
    bits|=4;
  if (DocTXTConvert("a$$RED$$b$$$$c\n","ab$$c\n"))
    bits|=8;
  if (DocTXTConvert("$$LK,\"Visible\",A=\"FI:::/Doc/Start.DD\"$$\n","Visible\n"))
    bits|=16;
  if (DocTXTConvert("a$$HC,\"<b>hidden</b>\"$$\nb\n","a\nb\n"))
    bits|=32;

  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (FileWrite("B:/TXTProbe.DD.Z",text,StrLen(text))) {
    ToTXT("B:/TXTProbe");
    data=FileRead("B:/TXTProbe.TXT",&size);
    if (DocTXTBytes(data,size,"alpha beta gamma\n"))
      bits|=64;
    ToTXT("B:/TXTProbe","B:/TXTNarrow",8);
    data=FileRead("B:/TXTNarrow.TXT",&size);
    if (DocTXTBytes(data,size,"alpha be\nta gamma\n") &&
        left==Fs->win_left && right==Fs->win_right)
      bits|=128;
  }
  "DTX done %X\n",bits;
}
DocToTXTProbe;
