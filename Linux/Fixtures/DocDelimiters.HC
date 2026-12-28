// Text runs and writable delimiters from Terry A. Davis's Adam/DolDoc/DocPutS.HC.
Bool DelimTag(CDocEntry *e,U8 *want)
{
  return e->type_u8==DOCT_TEXT && e->tag && !StrCmp(e->tag,want) &&
         e->max_col==StrLen(want);
}

Bool DelimCase(U8 *source,I64 flags,U8 *first,I64 split=0,U8 *last=NULL)
{
  CDoc *doc=DocNew;
  CDocEntry *e;
  Bool ok=TRUE;
  doc->flags|=flags;
  DocPrint(doc,"%s",source);
  e=doc->head.next;
  if (first) {
    if (e==doc || !DelimTag(e,first)) ok=FALSE;
    e=e->next;
  }
  if (split) {
    if (e==doc || e->type_u8!=split) ok=FALSE;
    e=e->next;
  }
  if (last) {
    if (e==doc || !DelimTag(e,last)) ok=FALSE;
    e=e->next;
  }
  if (e!=doc) ok=FALSE;
  DocDel(doc);
  return ok;
}

I64 DelimDefault()
{
  I64 bits=0,plain=DOCF_PLAIN_TEXT,tabs=DOCF_PLAIN_TEXT_TABS,noc=DOCF_NO_CURSOR;
  if (DelimCase("a\tb",0,"a",DOCT_TAB,"b")) bits|=1;
  if (DelimCase("a\tb",plain,"a",DOCT_TAB,"b")) bits|=2;
  if (DelimCase("a\tb",tabs,"a\tb")) bits|=4;
  if (DelimCase("a\tb",tabs|noc,"a\tb")) bits|=8;
  if (DelimCase("a\tb\n",tabs|noc,"a\tb",DOCT_NEW_LINE)) bits|=16;
  if (DelimCase("a\tb",plain|tabs|noc,"a\tb")) bits|=32;
  if (DelimCase("a\x05" "b",tabs,"a",DOCT_CURSOR,"b")) bits|=64;
  if (DelimCase("a\x05" "b",tabs|noc,"ab")) bits|=128;
  if (DelimCase("a\x01\x05\x1E\x1F" "b",noc,"a\x1F" "b")) bits|=256;
  if (DelimCase("a\x01\x05\x1E\x1F" "b\n",noc,"a\x01\x1E\x1F" "b",DOCT_NEW_LINE)) bits|=512;
  if (DelimCase("a\r\r\n\rb",0,"a",DOCT_NEW_LINE,"b")) bits|=1024;
  if (DelimCase("a\n\r\rb",tabs,"a",DOCT_NEW_LINE,"b")) bits|=2048;
  if (DelimCase("a$$FG,4$$b",0,"a",DOCT_FOREGROUND,"b")) bits|=4096;
  if (DelimCase("a$$FG,4$$b",plain,"a$$FG,4$$b")) bits|=8192;
  if (DelimCase("a\xFF\xF1\x1F" "b",noc,"a\xFF\xF1\x1F" "b")) bits|=16384;
  if (DelimCase("\x05",noc,"")) bits|=32768;
  return bits;
}

I64 DelimEdited()
{
  I64 bits=0,plain=DOCF_PLAIN_TEXT,tabs=DOCF_PLAIN_TEXT_TABS,noc=DOCF_NO_CURSOR;
  I64 flags=GetRFlags;
  U32 *rich=char_bmp_zero_tab_cr_nl_cursor_dollar;
  U32 *text=char_bmp_zero_tab_cr_nl_cursor,*wide=char_bmp_zero_cr_nl_cursor;
  U32 *white=char_bmp_white_space;
  U32 r0=*rich,r1=rich[1],t0=*text,t1=text[1],w0=*wide,w1=wide[1],s0=*white;
  CLI
  Btr(rich,'\t');
  Btr(rich,'$$');
  if (DelimCase("a\tb",0,"a\tb")) bits|=1;
  if (DelimCase("a$$FG,4$$b",0,"a$$FG,4$$b")) bits|=2;
  if (DelimCase("a\tb",plain,"a",DOCT_TAB,"b")) bits|=4;
  Btr(text,'\t');
  Bts(text,'$$');
  if (DelimCase("a\tb",plain,"a\tb")) bits|=8;
  if (DelimCase("a$$FG,4$$b",plain,"a",DOCT_FOREGROUND,"b")) bits|=16;
  Bts(wide,'\t');
  Bts(wide,'$$');
  if (DelimCase("a\tb",tabs,"a",DOCT_TAB,"b")) bits|=32;
  if (DelimCase("a$$FG,4$$b",tabs,"a",DOCT_FOREGROUND,"b")) bits|=64;
  if (DelimCase("a\tb",tabs|plain,"a",DOCT_TAB,"b")) bits|=128;
  Btr(rich,CH_CURSOR);
  if (DelimCase("a\x05" "b",0,"a\x05" "b")) bits|=256;
  Btr(text,'\n');
  if (DelimCase("a\nb",plain,"a\nb")) bits|=512;
  Btr(wide,'\r');
  if (DelimCase("a\rb",tabs,"a\rb")) bits|=1024;
  *rich=r0;rich[1]=r1;
  *text=t0;text[1]=t1;
  *wide=w0;wide[1]=w1;
  Btr(white,'\t');
  if (DelimCase("a\tb",tabs|noc,"ab")) bits|=2048;
  if (DelimCase("a\tb\n",tabs|noc,"a\tb",DOCT_NEW_LINE)) bits|=4096;
  Bts(white,1);
  if (DelimCase("a\x01" "b",noc,"a\x01" "b")) bits|=8192;
  Bts(white,CH_CURSOR);
  if (DelimCase("a\x05" "b",noc,"a\x05" "b")) bits|=16384;
  if (DelimCase("a\x05" "b\n",noc,"ab",DOCT_NEW_LINE)) bits|=32768;
  *white=s0;
  SetRFlags(flags);
  return bits;
}

I64 DelimStorage()
{
  I64 bits=0,size;
  CDoc *doc=DocNew;
  CDocEntry *e;
  CBlkDev *bd;
  U8 *source=MAlloc(260),*small=StrNew("x"),*text,
     *file="B:/Delim.TXT",*before="abc\txyz\ncde\tfgh",*after="q\trs\ncde\tfgh";
  doc->flags|=DOCF_NO_CURSOR;
  source[0]='x';
  MemSet(source+1,CH_CURSOR,256);
  StrCpy(source+257,"\nx");
  DocPrint(doc,"%s",source);
  e=doc->head.next;
  if (DelimTag(e,"x") && MSize2(e->tag)==MSize2(small)) bits|=1;
  DocDel(doc);
  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  source[257]=0;
  DocPrint(doc,"%s",source);
  e=doc->head.next;
  if (DelimTag(e,"x") && MSize2(e->tag)==MSize2(small)) bits|=2;
  Free(small);
  Free(source);
  DocDel(doc);

  doc=DocNew;
  if (!DocPrint(doc,"$$$$") && DelimTag(doc->head.next,"$$")) bits|=4;
  DocDel(doc);
  doc=DocNew;
  doc->flags|=DOCF_DBL_DOLLARS;
  if (!DocPrint(doc,"$$$$") && doc->head.next->max_col==1 &&
      !StrCmp(doc->head.next->tag,"$$$$")) bits|=8;
  DocDel(doc);

  doc=DocNew;
  e=DocPrint(doc,"$$\x05$$");
  if (!e && doc->head.next->type_u8==DOCT_CURSOR &&
      DelimTag(doc->head.last,"$$")) bits|=16;
  DocDel(doc);
  doc=DocNew;
  e=DocPrint(doc,"$$\x05\x05$$after");
  if (e && e->type_u8==DOCT_ERROR && e->last->type_u8==DOCT_CURSOR &&
      e->last->last->type_u8==DOCT_CURSOR && DelimTag(e->next,"after")) bits|=32;
  DocDel(doc);
  doc=DocNew;
  e=DocPrint(doc,"$$\x05" "FG,\x05" "4$$after");
  if (e && e->type_u8==DOCT_FOREGROUND && e->last->type_u8==DOCT_CURSOR &&
      e->last->last->type_u8==DOCT_CURSOR && DelimTag(e->next,"after")) bits|=64;
  DocDel(doc);
  doc=DocNew;
  e=DocPrint(doc,"$$FG,4$$ok$$unfinished");
  if (e && DelimTag(e->next,"ok") && e->next->next==doc) bits|=128;
  DocDel(doc);

  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (FileWrite(file,before,StrLen(before))) bits|=256;
  text=DocLineRead(file,1);
  if (text && !StrCmp(text,"abc\txyz")) bits|=512;
  Free(text);
  text=DocLineRead(file,2);
  if (text && !StrCmp(text,"cde\tfgh")) bits|=1024;
  Free(text);
  DocLineWrite(file,1,"q\trs");
  text=FileRead(file,&size);
  if (text && size==StrLen(after) && !MemCmp(text,after,size)) bits|=2048;
  Free(text);
  return bits;
}

Bool DelimHook(CDoc *doc,U8 *data,I64 ch,I64 sc)
{
  I64 *v=data;
  v[0]++;
  v[1]=(v[1]<<8)+ch;
  if (v[2]) {
    doc->cur_entry=v[2];
    doc->cur_col=0;
  }
  if (v[3])
    doc->flags&=~v[3];
  return TRUE;
}

CDoc *DelimNew(I64 *v)
{
  CDoc *doc=DocNew;
  MemSet(v,0,4*sizeof(I64));
  doc->flags|=DOCF_DONT_SWAP_OUT;
  doc->user_put_key=&DelimHook;
  doc->user_put_data=v;
  return doc;
}

I64 DelimPartial()
{
  I64 bits=0,v[4],flags;
  U32 *safe=char_bmp_safe_dollar,prev;
  CDoc *doc=DelimNew(v);
  CDocEntry *e=DocPrint(doc,"%s","$$DA-TRM,A=\"Value:%5d\"$$");
  U8 *buf;
  doc->cur_entry=e;
  doc->cur_col=e->min_col;
  v[2]=doc;
  DocPrintPartial(doc,"abc");
  if (v[0]==3 && v[1]==0x616263) bits|=1;
  if (doc->cur_entry==doc && doc->head.last==e) bits|=2;
  DocDel(doc);

  doc=DelimNew(v);
  e=DocPrint(doc,"%s","$$DA-TRM,A=\"Value:%5d\"$$");
  doc->cur_entry=doc;
  v[2]=e;
  DocPrintPartial(doc,"\nxy");
  if (v[0]==1 && v[1]=='\n') bits|=4;
  if (doc->cur_entry==e->last && DelimTag(e->last,"xy") &&
      doc->cur_col==2) bits|=8;
  DocDel(doc);

  doc=DelimNew(v);
  flags=GetRFlags;
  CLI
  prev=safe[2];
  Btr(safe,'X');
  DocPrintPartial(doc,"aXbXc");
  safe[2]=prev;
  SetRFlags(flags);
  if (v[0]==2 && v[1]==0x5858) bits|=16;
  if (DelimTag(doc->head.next,"abc") && doc->cur_col==3) bits|=32;
  DocDel(doc);

  doc=DelimNew(v);
  doc->flags|=DOCF_OVERSTRIKE;
  v[3]=DOCF_OVERSTRIKE;
  DocPrintPartial(doc,"abc");
  if (v[0]==1 && v[1]=='a' && DelimTag(doc->head.next,"bc")) bits|=64;
  DocDel(doc);

  doc=DelimNew(v);
  doc->flags|=DOCF_IN_DOLLAR;
  v[3]=DOCF_IN_DOLLAR;
  DocPrintPartial(doc,"abc");
  if (v[0]==1 && v[1]=='a' && DelimTag(doc->head.next,"bc")) bits|=128;
  DocDel(doc);

  doc=DelimNew(v);
  DocPrintPartial(doc,"abcd");
  e=doc->cur_entry;
  e->max_col=256;
  doc->cur_col=1;
  DocPrintPartial(doc,"XY");
  if (!StrCmp(e->tag,"aXYbcd") && e->max_col==258 && doc->cur_col==3)
    bits|=256;
  buf=MAlloc(259,doc->mem_task);
  if (MSize2(e->tag)==MSize2(buf)) bits|=512;
  Free(buf);
  DocDel(doc);

  doc=DelimNew(v);
  doc->flags|=DOCF_PLAIN_TEXT_TABS;
  DocPrintAtomic(doc,"a\tb");
  if (DelimTag(doc->head.next,"a\tb")) bits|=1024;
  if (!(doc->flags&DOCF_NO_CURSOR) && doc->flags&DOCF_PLAIN_TEXT_TABS)
    bits|=2048;
  DocDel(doc);
  return bits;
}

U0 DocDelimiters()
{
  I64 a=DelimDefault,b=DelimEdited,c=DelimStorage,d=DelimPartial;
  "Doc delimiters %X %X %X %X DONE\n",a,b,c,d;
}
DocDelimiters;
