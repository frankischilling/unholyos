#include "DolDoc.hpp"

extern "C" CDoc *DocLineReadDoc(const char *filename,int64_t flags);
extern "C" void DocLineTop(CDoc *doc);

extern "C" char *DocLineReadCpp(const char *filename,int64_t line,CTask *mem_task)
{
  char *res=nullptr;
  auto *doc=DocLineReadDoc(filename,DOCF_PLAIN_TEXT_TABS|DOCF_NO_CURSOR);
  if (!doc)
    return nullptr;
  if (DocGoToLineCpp(doc,line) && doc->cur_entry->Type()==DOCT_TEXT)
    res=StrNew(doc->cur_entry->tag,MemTaskHeap(mem_task));
  DocDelCpp(doc);
  return res;
}

extern "C" char *DocLineWriteCpp(const char *filename,int64_t line,const char *st)
{
  auto *doc=DocLineReadDoc(filename,DOCF_PLAIN_TEXT_TABS|DOCF_NO_CURSOR);
  if (!doc)
    return nullptr;
  if (DocGoToLineCpp(doc,line)) {
    if (doc->cur_entry->Type()==DOCT_TEXT) {
      auto *text=StrNew(st,MemTaskHeap(doc->mem_task));
      if (!text) {
        DocDelCpp(doc);
        return nullptr;
      }
      Free(doc->cur_entry->tag);
      doc->cur_entry->tag=text;
    } else {
      const uint64_t arg=reinterpret_cast<uintptr_t>(st);
      DocPrintCpp(doc,"%s",1,&arg);
    }
    DocLineTop(doc);
    DocWriteCpp(doc,false);
  }
  DocDelCpp(doc);
  return nullptr;
}
