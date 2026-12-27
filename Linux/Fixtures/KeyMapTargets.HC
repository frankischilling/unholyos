// Compare the KeyDescSet sites in Terry A. Davis's Adam/DolDoc/DocPutKey.HC.
// Number addresses by first occurrence so relocation does not affect the result.
U8 *key_target[256];
I64 key_target_count,key_target_sc[256];
U8 key_target_desc[256][64];

I64 KeyTargetNumber(I64 sc)
{
  I64 i;
  if (!keydev.hndlr) return 0;
  for (i=0;i<key_target_count;i++)
    if (key_target[i]==keydev.hndlr)
      return i+1;
  if (i==256 || StrLen(keydev.desc)>=64) return 0;
  key_target_sc[i]=sc;
  StrCpy(key_target_desc[i],keydev.desc);
  key_target[i]=keydev.hndlr;
  return ++key_target_count;
}

I64 KeyTargetTables()
{
  CDoc *doc=DocNew;
  CDocEntry *e;
  I64 bits=0;
  Bool tab,nl,cr,plain,hi,show;
  doc->flags|=DOCF_DONT_SWAP_OUT;
  doc->flags&=~(DOCF_PLAIN_TEXT|DOCF_PLAIN_TEXT_TABS|DOCF_OVERSTRIKE);
  PUSHFD
  CLI
  tab=LBtr(char_bmp_printable,CH_CTRLI);
  nl=LBtr(char_bmp_printable,CH_CTRLJ);
  cr=LBtr(char_bmp_printable,CH_CTRLM);
  plain=LBts(char_bmp_printable,CH_CTRLT);
  hi=LBts(char_bmp_printable,0x141);
  show=LBts(char_bmp_displayable,0x141);
  DocPutKey(doc,CH_CTRLI,SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Dol /Indent 2")) bits|=1;
  DocPutKey(doc,CH_CTRLJ,SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Char  /Page Break")) bits|=2;
  DocPutKey(doc,CH_CTRLM,SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Cmd /Personal Menu")) bits|=4;
  DocPutKey(doc,CH_CTRLT,SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Char  /'t'")) bits|=8;
  DocPutKey(doc,CH_CTRLT);
  if (!(doc->flags&DOCF_PLAIN_TEXT)) bits|=16;
  DocPutKey(doc,0x141,SCF_KEY_DESC);
  if (!StrCmp(keydev.desc,"Char  /'A'")) bits|=32;
  DocPutKey(doc,0x141);
  e=doc->head.next;
  if (e!=doc && e->type_u8==DOCT_TEXT && e->tag[0]=='A' &&
      e->tag[1]==1 && !e->tag[2]) bits|=64;
  DocPutKey(doc,CH_CTRLI);
  if (doc->head.last->type_u8==DOCT_INDENT) bits|=128;
  LBEqu(char_bmp_displayable,0x141,show);
  LBEqu(char_bmp_printable,0x141,hi);
  LBEqu(char_bmp_printable,CH_CTRLT,plain);
  LBEqu(char_bmp_printable,CH_CTRLM,cr);
  LBEqu(char_bmp_printable,CH_CTRLJ,nl);
  LBEqu(char_bmp_printable,CH_CTRLI,tab);
  POPFD
  DocDel(doc);
  return bits;
}

U0 KeyMapTargets()
{
  static I64 mods[6]={SCF_NO_SHIFT,SCF_SHIFT,SCF_NO_SHIFT|SCF_CTRL,
             SCF_SHIFT|SCF_CTRL,SCF_NO_SHIFT|SCF_ALT,SCF_SHIFT|SCF_ALT};
  I64 i,j,k,ch,sc,n=0,chars=0,bits=0;
  U64 hash=1,addr=1;
  CDoc *doc=DocNew;
  doc->flags|=DOCF_DONT_SWAP_OUT;
  key_target_count=0;
  for (i=0;i<6;i++)
    for (j=0;j<256;j++) {
      sc=j|mods[i]|SCF_KEY_DESC;
      ch=ScanCode2Char(sc);
      *keydev.desc=0;
      keydev.hndlr=NULL;
      DocPutKey(doc,ch,sc);
      if (*keydev.desc) {
        if (!StrNCmp(keydev.desc,"Char  /",7)) chars++;
        else n++;
        hash=hash*131+i;
        hash=hash*131+j;
        for (k=0;keydev.desc[k];k++)
          hash=hash*131+keydev.desc[k];
        addr=addr*131+KeyTargetNumber(sc);
      }
    }
  if (n==120 && chars==114) bits|=1;
  if (hash==0x239A539406B755CB) bits|=2;
  if (addr==0x759E574EFF9C4293) bits|=4;
  if (key_target_count==83) bits|=8;
  doc->flags|=DOCF_SUPERSCRIPT_MODE;
  sc=SCF_CTRL|SCF_KEY_DESC|Char2ScanCode('p');
  DocPutKey(doc,CH_CTRLP,sc);
  if (!StrCmp(keydev.desc,"Dol /Toggle Super or Sub script") &&
      KeyTargetNumber(sc)==84) bits|=16;
  doc->flags^=DOCF_SUPERSCRIPT_MODE|DOCF_SUBSCRIPT_MODE;
  sc|=SCF_SHIFT;
  DocPutKey(doc,CH_CTRLP,sc);
  if (KeyTargetNumber(sc)==84) bits|=32;
  DocDel(doc);
  "Key targets %X %X %d DONE\n",bits,KeyTargetTables,key_target_count;
}
KeyMapTargets;
