#define DFK_SUPER 0x400000000
#define DFK_SUB   0x800000000
#define DFK_SCRIPT (DFK_SUPER|DFK_SUB)

Bool DocFormatGesture(CDoc *doc,CDoc *expected,I64 ch,I64 scan,U8 *command,
                      U8 *desc)
{
  CDocEntry *last=doc->head.last;
  I64 script=doc->flags&DFK_SCRIPT;
  Bool okay;
  DocPutKey(doc,ch,scan|SCF_KEY_DESC);
  okay=doc->head.last==last && (doc->flags&DFK_SCRIPT)==script &&
       keydev.desc && !StrCmp(keydev.desc,desc);
  DocPutKey(doc,ch,scan);
  DocPrint(expected,"%s",command);
  return okay;
}

Bool DocFormatPair(CDoc *doc,CDoc *expected,I64 ch,I64 scan,
                   U8 *on,U8 *off,U8 *on_desc,U8 *off_desc)
{
  Bool okay=DocFormatGesture(doc,expected,ch,SCF_CTRL|scan,on,on_desc);
  return DocFormatGesture(doc,expected,ch,SCF_CTRL|SCF_SHIFT|scan,off,off_desc) &&
         okay;
}

U0 DocFormatKeyProbe()
{
  CDoc *doc=DocNew,*expected=DocNew;
  U8 *actual,*wanted;
  I64 size,wanted_size,bits=0;
  Bool scripts;
  doc->flags|=DOCF_NO_CURSOR;
  expected->flags|=DOCF_NO_CURSOR;
  DocPutKey(doc,CH_CTRLI,SC_TAB);
  DocPrint(expected,"\t");
  DocPutKey(doc,CH_CTRLI,SCF_CTRL|SC_TAB);
  if (DocFormatPair(doc,expected,CH_CTRLI,0x17,"$$ID,2$$","$$ID,-2$$",
                   "Dol /Indent 2","Dol /Unindent 2"))
    bits|=1;
  if (DocFormatPair(doc,expected,CH_CTRLK,0x25,"$$BK,1$$","$$BK,0$$",
                   "Dol /Blinking Text On","Dol /Blinking Text Off"))
    bits|=2;
  if (DocFormatPair(doc,expected,CH_CTRLU,0x16,"$$UL,1$$","$$UL,0$$",
                   "Dol /Underline On","Dol /Underline Off"))
    bits|=4;
  if (DocFormatPair(doc,expected,CH_CTRLW,0x11,"$$WW,1$$","$$WW,0$$",
                   "Dol /Word Wrap On","Dol /Word Wrap Off"))
    bits|=8;
  if (DocFormatPair(doc,expected,CH_CTRLZ,0x2C,"$$IV,1$$","$$IV,0$$",
                   "Dol /Inverted Text On","Dol /Inverted Text Off"))
    bits|=16;

  scripts=DocFormatGesture(doc,expected,CH_CTRLP,SCF_CTRL|0x19,"$$SY,-3$$",
                           "Dol /Toggle Superscript") &&
          (doc->flags&DFK_SCRIPT)==DFK_SUPER;
  scripts&=DocFormatGesture(doc,expected,CH_CTRLP,SCF_CTRL|SCF_SHIFT|0x19,
                            "$$SY,0$$","Dol /Toggle Super or Sub script") &&
           !(doc->flags&DFK_SCRIPT);
  scripts&=DocFormatGesture(doc,expected,CH_CTRLP,SCF_CTRL|SCF_SHIFT|0x19,
                            "$$SY,3$$","Dol /Toggle Subscript") &&
           (doc->flags&DFK_SCRIPT)==DFK_SUB;
  scripts&=DocFormatGesture(doc,expected,CH_CTRLP,SCF_CTRL|0x19,"$$SY,0$$",
                            "Dol /Toggle Super or Sub script") &&
           !(doc->flags&DFK_SCRIPT);
  if (scripts)
    bits|=32;

  actual=DocSave(doc,&size);
  wanted=DocSave(expected,&wanted_size);
  if (size && size==wanted_size && !MemCmp(actual,wanted,size))
    bits|=64;
  Free(actual);
  Free(wanted);
  DocDel(doc);
  DocDel(expected);

  doc=DocNew;
  doc->flags|=DOCF_PLAIN_TEXT|DOCF_NO_CURSOR;
  DocPutKey(doc,CH_CTRLU,SCF_CTRL|0x16);
  actual=DocSave(doc,&size);
  if (size==6 && !MemCmp(actual,"$$UL,1$$",size))
    bits|=128;
  Free(actual);
  DocDel(doc);
  "Format Keys %X\n",bits;
}

DocFormatKeyProbe;
