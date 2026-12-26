// Adam/DolDoc/DocPutS.HC sends string fragments and key events separately.
I64 line_count,line_events[10],line_keys,line_strings,line_bytes;
CTask *line_owner;

Bool LineOutputKey(I64 ch,I64 sc)
{
  if (Fs!=line_owner) return FALSE;
  if (line_count<10)
    line_events[line_count++]=ch+0x10000;
  line_keys++;
  return TRUE;
}

Bool LineOutputString(U8 *s)
{
  if (Fs!=line_owner) return FALSE;
  if (line_count<10)
    line_events[line_count++]=StrLen(s)*256+*s;
  line_bytes+=StrLen(s);
  line_strings++;
  return TRUE;
}

U0 DocLineOutput()
{
  static I64 expected[10]={0x161,0x224,0,0x224,0x364,0x224,0,0x10009,0x368,0x1000A};
  CDoc *doc=DocNew;
  CDocEntry *e,*next;
  CKeyDevEntry *hook;
  I64 i,j,bits=0,t,ticks[9];
  U8 s[129];
  DocPrint(doc,"abcdefg\thij\nnext");
  e=doc->head.next;
  e->tag[1]=e->tag[2]=e->tag[6]=36;
  line_owner=Fs;
  line_count=line_keys=line_strings=line_bytes=0;
  hook=KeyDevAdd(&LineOutputKey,&LineOutputString,0x20000000);
  DocLock(doc);
  next=DocPutLine(doc,e);
  if (!DocLock(doc)) bits|=1;
  DocUnlock(doc);
  if (next && next->tag && !StrCmp(next->tag,"next")) bits|=2;
  if (e->tag[1]==36 && e->tag[2]==36 && e->tag[6]==36) bits|=4;
  if (line_count==10 && line_keys==2 && line_strings==8 &&
      !MemCmp(line_events,expected,sizeof(expected))) bits|=8;
  if (DocPutLine(doc,doc)==doc && line_keys==3) bits|=16;
  DocDel(doc);
  doc=DocNew;
  MemSet(s,'x',128);
  s[128]=0;
  DocPrint(doc,"%s",s);
  e=doc->head.next;
  line_keys=line_strings=line_bytes=0;
  for (i=0;i<9;i++) {
    t=GetTSC;
    for (j=0;j<512;j++)
      next=DocPutLine(doc,e);
    ticks[i]=GetTSC-t;
  }
  KeyDevRem(hook);
  line_owner=NULL;
  if (line_keys==9*512 && line_strings==9*512 &&
      line_bytes==9*512*128 && next==doc) bits|=32;
  DocDel(doc);
  for (i=0;i<9;i++)
    "Line clocks %d %d\n",i,ticks[i];
  "Line output %X %d %d %d DONE\n",bits,line_keys,line_strings,line_bytes;
}
DocLineOutput;
