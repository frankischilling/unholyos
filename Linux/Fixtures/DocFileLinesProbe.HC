Bool DocFileLineMatches(U8 *filename,I64 line,U8 *expected,CTask *task=NULL)
{
  U8 *text=DocLineRead(filename,line,task);
  Bool matches;
  if (expected)
    matches=text && !StrCmp(text,expected);
  else
    matches=!text;
  Free(text);
  return matches;
}

I64 DocPersistencePolicyProbe()
{
  CDoc *doc=DocNew("B:/DocPolicy.DD"),*copy,*reopened,*owned;
  CDocEntry *entry;
  I64 checks=0,size,old_data=doldoc.type_flags_data[0],
      old_flags=doldoc.dft_de_flags[DOCT_LINK];
  U8 *text;

  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"abc\tdef\n");
  entry=doc->head.next;
  if (!DocEntrySize(doc,NULL) &&
      DocEntrySize(doc,entry)==MSize2(entry)+MSize2(entry->tag))
    checks|=1;

  doldoc.type_flags_data[0]=old_data|1<<DOCT_TAB;
  copy=DocCopy(doc,doc->head.next,doc->head.last);
  EdSelAll(doc,TRUE);
  ClipCopy(doc);
  DocWrite(doc);
  doldoc.type_flags_data[0]=old_data;
  text=FileRead("B:/DocPolicy.DD",&size);
  if (text && size==7 && !MemCmp(text,"abcdef\n",size))
    checks|=2;
  Free(text);
  copy->flags|=DOCF_NO_CURSOR;
  text=DocSave(copy,&size);
  if (text && size==7 && !MemCmp(text,"abcdef\n",size))
    checks|=4;
  Free(text);
  DocDel(copy);
  copy=DocNew;
  copy->flags|=DOCF_NO_CURSOR;
  ClipPaste(copy);
  text=DocSave(copy,&size);
  if (text && size==7 && !MemCmp(text,"abcdef\n",size))
    checks|=8;
  Free(text);
  DocDel(copy);
  ClipDel;
  reopened=DocRead("B:/DocPolicy.DD");
  reopened->flags|=DOCF_NO_CURSOR;
  text=DocSave(reopened,&size);
  if (text && size==7 && !MemCmp(text,"abcdef\n",size))
    checks|=16;
  Free(text);
  DocDel(reopened);
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  doldoc.dft_de_flags[DOCT_LINK]=old_flags|DOCEF_SKIP_IN_FORM;
  entry=DocPrint(doc,"$$LK,\"go\",A=\"FI:B:/DocPolicy.DD\"$$");
  text=DocSave(doc,&size);
  if (entry->de_flags&DOCEF_SKIP_IN_FORM &&
      text && !StrCmp(text,"$$LK,\"go\",A=\"FI:B:/DocPolicy.DD\"$$") &&
      DocEntrySize(doc,entry)==MSize2(entry)+MSize2(entry->tag)+MSize2(entry->aux_str))
    checks|=32;
  Free(text);
  doldoc.dft_de_flags[DOCT_LINK]=old_flags;
  DocDel(doc);

  owned=DocNew(,adam_task);
  entry=CAlloc(sizeof(CDocEntry),adam_task);
  entry->type_u8=DOCT_LST;
  entry->de_flags=DOCEF_TAG|DOCEF_LST;
  DocDataFmt(owned,entry,0);
  if (entry->tag && !StrCmp(entry->tag,"[]") &&
      MHeapCtrl(entry->tag)==adam_task->data_heap)
    checks|=64;
  Free(entry->tag);
  Free(entry);
  DocDel(owned);
  return checks;
}

U0 DocFileLinesProbe()
{
  CBlkDev *bd;
  CDoc *doc;
  CDocEntry *entry;
  CDC *dc;
  I64 checks=0,size,lines=0;
  U8 *filename="B:/DocFileLines.TXT",*gr_filename="B:/DocFileLines.GR",
      *before="alpha\nbeta\t9\n\nomega\n",
      *after="alpha\nrank: 42%\ninserted\nomega\n",*text;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (FileWrite(filename,before,StrLen(before)))
    checks|=1;
  if (DocFileLineMatches(filename,1,"alpha") &&
      DocFileLineMatches(filename,2,"beta\t9",Fs) &&
      DocFileLineMatches(filename,4,"omega"))
    checks|=2;
  if (DocFileLineMatches(filename,3,NULL) &&
      DocFileLineMatches(filename,99,NULL))
    checks|=4;
  if (!DocLineWrite(filename,2,"rank: 42%") &&
      DocFileLineMatches(filename,2,"rank: 42%"))
    checks|=8;
  if (!DocLineWrite(filename,3,"inserted") &&
      DocFileLineMatches(filename,3,"inserted"))
    checks|=16;
  DocLineWrite(filename,99,"outside");
  text=FileRead(filename,&size);
  if (text && size==StrLen(after) && !MemCmp(text,after,size))
    checks|=32;
  Free(text);

  dc=DCNew(8,4);
  DCFill(dc,RED);
  if (GRWrite(gr_filename,dc)>0) {
    doc=DocNew;
    if (DocType(doc,gr_filename,2) && !DocType(doc,"B:/DocFileLines.XYZ")) {
      entry=doc->head.next;
      if (entry->type_u8==DOCT_SPRITE && entry->bin_data &&
          entry->bin_data->size) {
        for (entry=entry->next;entry!=doc;entry=entry->next)
          if (entry->type_u8==DOCT_NEW_LINE)
            lines++;
        if (lines==2)
          checks|=64;
      }
    }
    DocDel(doc);
  }
  DCDel(dc);
  checks|=DocPersistencePolicyProbe()<<7;
  "Doc file lines %X DONE\n",checks;
}

DocFileLinesProbe;
