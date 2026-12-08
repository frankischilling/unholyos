#include "DolDoc.hpp"

static bool DocSafeDollar(uint8_t ch)
{
  return char_bmp_safe_dollar[ch>>5] & (uint32_t{1}<<(ch&31));
}

static bool DocInsertTextRun(CDoc &doc, char *first, char *last)
{
  auto *entry=doc.cur_entry;
  const size_t size=last-first;
  if (IsEditableText(*entry)) {
    const auto col=doc.cur_col;
    const size_t len=StrLen(entry->tag);
    if (col<0 || uint64_t(col)>len || size>UINT32_MAX-entry->max_col)
      return false;
    auto *tag=reinterpret_cast<char *>(MAlloc(len+size+1,MemTaskHeap(doc.mem_task)));
    if (!tag)
      return false;
    MemCpy(tag,entry->tag,col);
    MemCpy(tag+col,first,size);
    MemCpy(tag+col+size,entry->tag+col,len-col+1);
    Free(entry->tag);
    entry->tag=tag;
    entry->max_col+=size;
    doc.cur_col+=size;
  } else {
    const auto ch=*last;
    *last=0;
    auto *inserted=DocEntryNewTag(doc,*entry,first);
    *last=ch;
    if (!inserted)
      return false;
    inserted->type=DOCT_TEXT | doc.settings_head.dft_text_attr<<8;
    inserted->de_flags=DOCEF_TAG;
    DocEntryInsert(*inserted,*entry);
    doc.cur_entry=inserted;
    doc.cur_col=size;
  }
  DocRemSoftNewLines(doc,doc.cur_entry);
  return true;
}

static void DocPrintPartialBuffer(CDoc &doc, char *buf)
{
  if (doc.user_put_s &&
      CallHolyC3(doc.user_put_s, reinterpret_cast<uintptr_t>(&doc),
                 reinterpret_cast<uintptr_t>(doc.user_put_data),
                 reinterpret_cast<uintptr_t>(buf)))
    return;
  const bool unlock=DocLock(doc);
  for (auto *ptr=buf; *ptr;) {
    if (doc.cur_entry->Type()==DOCT_DATA ||
        (doc.flags&(DOCF_OVERSTRIKE|DOCF_IN_DOLLAR)) || !DocSafeDollar(*ptr)) {
      DocPutKeyCpp(&doc,uint8_t(*ptr++),0);
    } else {
      auto *first=ptr++;
      while (DocSafeDollar(*ptr))
        ptr++;
      if (!DocInsertTextRun(doc,first,ptr))
        break;
    }
  }
  if (unlock)
    DocUnlock(doc);
  if (!(doc.flags&DOCF_DONT_SWAP_OUT))
    _YIELD();
}

extern "C" void DocPrintPartialModule(CDoc *doc,const char *text)
{
  if (auto *buf=StrNew(text,CurrentTask()->data_heap)) {
    DocPrintPartialBuffer(*doc,buf);
    Free(buf);
  }
}

extern "C" void DocPrintPartialCpp(CDoc *doc,const char *fmt,int64_t argc,
                                    const uint64_t *argv)
{
  if (!doc)
    doc=DocPut();
  if (!doc || doc->doc_signature!=DOC_SIGNATURE_VAL)
    return;
  if (auto *buf=StrPrintJoin(nullptr,fmt,argc,argv)) {
    DocPrintPartialBuffer(*doc,buf);
    Free(buf);
  }
}

extern "C" void DocPrintAtomicCpp(CDoc *doc,const char *fmt,int64_t argc,
                                   const uint64_t *argv)
{
  if (!doc)
    doc=DocPut();
  if (!doc || doc->doc_signature!=DOC_SIGNATURE_VAL)
    return;
  auto *buf=StrPrintJoin(nullptr,fmt,argc,argv);
  if (!buf)
    return;
  const bool unlock=DocLock(*doc);
  const auto flags=doc->flags;
  doc->flags|=DOCF_NO_CURSOR;
  DocPutS(*doc,buf,StrLen(buf));
  DocRecalc(*doc);
  doc->flags=flags;
  if (unlock)
    DocUnlock(*doc);
  Free(buf);
}


extern "C" void DocDumpBusy(int64_t us_delay);

extern "C" void DocDump(CDoc *doc,int64_t us_delay)
{
  if (!doc)
    return;
  const bool unlock=DocLock(*doc);
  auto *entry=doc->head.next;
  while (entry!=&doc->head) {
    CDocEntryBase *end;
    auto *text=DocScanLineCpp(doc,entry,nullptr,&end);
    if (!text)
      break;
    PutS(text);
    Free(text);
    entry=end;
    if (entry->Type()==DOCT_NEW_LINE) {
      PutS("\n");
      DocDumpBusy(us_delay);
      entry=entry->next;
    }
  }
  if (unlock)
    DocUnlock(*doc);
}

extern "C" CDocEntryBase *DocPutLineCpp(CDoc *doc,CDocEntryBase *entry)
{
  if (!doc)
    doc=DocPut();
  if (!doc || doc->doc_signature!=DOC_SIGNATURE_VAL || !entry)
    return nullptr;
  const bool unlock=DocLock(*doc);
  while (entry!=&doc->head && entry->Type()!=DOCT_NEW_LINE) {
    if ((entry->de_flags&DOCEF_TAG) && entry->tag) {
      for (const char *tag=entry->tag;*tag;tag++) {
        char bytes[]{*tag,static_cast<char>(*tag=='$'?'$':0),0};
        PutS(bytes);
      }
    } else if (entry->Type()==DOCT_TAB)
      PutS("\t");
    entry=entry->next;
  }
  PutS("\n");
  if (unlock)
    DocUnlock(*doc);
  return entry==&doc->head?entry:entry->next;
}
