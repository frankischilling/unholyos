#define DLK_FILTER_SKIP 0x200000000000000
#define DLK_SKIP        0x40000000000000
#define DLK_DELETE      (SCF_CTRL|0x15)
#define DLK_EXPAND      (SCF_CTRL|0x18)
#define DLK_COLLAPSE    (DLK_EXPAND|SCF_SHIFT)

CDocEntry *DocLineKeyTag(CDoc *doc,U8 *name)
{
  CDocEntry *entry=doc->head.next;
  while (entry!=doc) {
    if (entry->tag && StrMatch(name,entry->tag))
      return entry;
    entry=entry->next;
  }
  return doc;
}

U0 DocLineKeyAt(CDoc *doc,CDocEntry *entry)
{
  doc->cur_entry=entry;
  doc->cur_col=entry->min_col;
  DocRecalc(doc);
}

Bool DocLineKeySaved(CDoc *doc,U8 *expected)
{
  I64 size;
  U8 *data=DocSave(doc,&size);
  Bool matches=data && size==StrLen(expected) && !MemCmp(data,expected,size);
  Free(data);
  return matches;
}

U0 DocLineTreeKeyProbe()
{
  I64 bits=0;
  CDoc *doc=DocNew;
  CDocEntry *entry,*next,*old,*hidden,*outer,*inner,*child,*tagged,*leaf;
  U8 *source="first\nleft$$FG,2$$right\nnext line\n";
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"%s",source);
  old=DocLineKeyTag(doc,"right");
  next=DocLineKeyTag(doc,"next line");
  DocLineKeyAt(doc,old);
  DocPutKey(doc,CH_CTRLY,DLK_DELETE|SCF_KEY_DESC);
  if (keydev.desc && !StrCmp(keydev.desc,"Edit/Delete Line") && doc->cur_entry==old) {
    DocPutKey(doc,CH_CTRLY,DLK_DELETE|SCF_SHIFT);
    if (DocLineKeySaved(doc,source))
      bits|=1;
  }
  doc->cur_col=2;
  DocPutKey(doc,CH_CTRLY,DLK_DELETE);
  if (doc->cur_entry==next && doc->cur_col==next->min_col &&
      DocLineKeySaved(doc,"first\nnext line\n"))
    bits|=2;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"$$WW,1$$$$RM,12$$keepfirst0 deletehere stayafter0\n");
  DocRecalc(doc);
  DocLineKeyAt(doc,DocLineKeyTag(doc,"deletehere"));
  old=doc->cur_entry;
  next=DocLineKeyTag(doc,"stayafter0");
  if (old!=doc && next!=doc && old->y!=next->y &&
      DocLineKeyTag(doc,"keepfirst0")->y!=old->y) {
    DocPutKey(doc,CH_CTRLY,DLK_DELETE);
    if (doc->cur_entry==next &&
        DocLineKeySaved(doc,"$$WW,1$$$$RM,12$$keepfirst0 stayafter0\n"))
      bits|=4;
  }
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"first\nhidden one\nhidden two\nerase\nlast\n");
  old=DocLineKeyTag(doc,"erase");
  hidden=DocLineKeyTag(doc,"hidden two");
  for (entry=DocLineKeyTag(doc,"hidden one");entry!=old;entry=entry->next)
    entry->de_flags|=DLK_FILTER_SKIP;
  DocLineKeyAt(doc,old);
  if (hidden->y==old->y && hidden->x==old->x) {
    DocPutKey(doc,CH_CTRLY,DLK_DELETE);
    if (DocLineKeySaved(doc,"first\nhidden one\nhidden two\nlast\n"))
      bits|=8;
  }
  DocDel(doc);

  doc=DocNew;
  DocPrint(doc,"$$TR-C,\"outer\"$$\n$$ID,2$$$$TR-C,\"inner\"$$\n");
  DocPrint(doc,"$$ID,2$$inner leaf\n$$ID,-2$$$$ID,-2$$\n");
  DocPrint(doc,"$$TX+TR-C,\"tagged\"$$\n$$ID,2$$tagged leaf\n$$ID,-2$$");
  DocRecalc(doc);
  outer=DocLineKeyTag(doc,"outer");
  inner=DocLineKeyTag(doc,"inner");
  child=DocLineKeyTag(doc,"inner leaf");
  tagged=DocLineKeyTag(doc,"tagged");
  leaf=DocLineKeyTag(doc,"tagged leaf");
  DocPutKey(doc,CH_CTRLO,DLK_COLLAPSE|SCF_KEY_DESC);
  if (keydev.desc && !StrCmp(keydev.desc,"Edit/Collapse") &&
      !(outer->de_flags&DOCEF_CHECKED_COLLAPSED)) {
    DocPutKey(doc,CH_CTRLO,DLK_COLLAPSE);
    if (outer->de_flags&DOCEF_CHECKED_COLLAPSED &&
        inner->de_flags&DOCEF_CHECKED_COLLAPSED && child->de_flags&DLK_SKIP)
      bits|=16;
    if (tagged->de_flags&DOCEF_CHECKED_COLLAPSED &&
        tagged->tag && tagged->tag[0]=='+' && leaf->de_flags&DLK_SKIP)
      bits|=32;
  }
  DocPutKey(doc,CH_CTRLO,DLK_EXPAND|SCF_KEY_DESC);
  if (keydev.desc && !StrCmp(keydev.desc,"Edit/Uncolapse") && leaf->de_flags&DLK_SKIP) {
    DocPutKey(doc,CH_CTRLO,DLK_EXPAND);
    if (!((outer->de_flags|inner->de_flags|tagged->de_flags)&DOCEF_CHECKED_COLLAPSED) &&
        !((child->de_flags|leaf->de_flags)&DLK_SKIP) &&
        tagged->tag && tagged->tag[0]=='-')
      bits|=64;
  }
  DocDel(doc);
  "Line Tree Keys %X\n",bits;
}

DocLineTreeKeyProbe;
