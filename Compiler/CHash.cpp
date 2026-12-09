#include "../Adam/DolDoc/DolDoc.hpp"
#include "CompilerA.hpp"

extern "C" uint8_t *DocSaveCpp(CDoc *doc, size_t *size);
extern "C" uint64_t FileWriteCpp(const char *name, const uint8_t *data,
                                 uint64_t size, uint64_t date, uint64_t attr);

// TempleOS Compiler/CHash.HC, memory accounting by Terry A. Davis.
int64_t HashEntrySize2(const CHash &entry)
{
  int64_t res=MSize2(&entry);
  if (!(entry.type&HTT_DICT_WORD))
    res+=MSize2(entry.str);
  if (entry.type&HTG_SRC_SYM) {
    const auto &sym=reinterpret_cast<const CHashSrcSym &>(entry);
    res+=MSize2(sym.src_link)+MSize2(sym.idx)+MSize2(sym.import_name);
    res+=LinkedLstSizeCpp(sym.ie_lst);
    if (entry.type&(HTT_FUN|HTT_EXPORT_SYS_SYM))
      res+=MSize2(sym.dbg_info);
    if (entry.type&HTT_CLASS)
      res+=MemberLstSize(reinterpret_cast<const CHashClass &>(entry));
    else if (entry.type&HTT_FUN) {
      res+=MemberLstSize(reinterpret_cast<const CHashFun &>(entry).cls);
      auto *dbg=static_cast<const CDbgInfo *>(sym.dbg_info);
      const auto alloc_size=MSize2(dbg);
      if (alloc_size>=sizeof(CMemUsed)+offsetof(CDbgInfo,body)) {
        const auto bytes=dbg->Size();
        if (bytes && bytes<=alloc_size-sizeof(CMemUsed))
          res+=int64_t(dbg->body[dbg->max_line+1-dbg->min_line])-dbg->body[0];
      }
    } else if (entry.type&HTT_DEFINE_STR)
      res+=MSize2(reinterpret_cast<const CHashDefineStr &>(entry).data);
    else if (entry.type&HTT_GLBL_VAR) {
      const auto &var=reinterpret_cast<const CHashGlblVar &>(entry);
      res+=LinkedLstSizeCpp(var.dim.next);
      if (!(var.flags&GVF_ALIAS))
        res+=MSize2(var.data_addr);
      if (var.fun_ptr) {
        const auto *fun=var.fun_ptr-var.fun_ptr->cls.ptr_stars_cnt;
        res+=HashEntrySize2(fun->cls.sym.hash);
      }
    }
  } else if ((entry.type&HTT_FILE) || ((entry.type&HTT_MODULE) &&
      StrCmpCpp(reinterpret_cast<const uint8_t *>(entry.str),
                reinterpret_cast<const uint8_t *>("/Kernel/Kernel"))))
    res+=MSize2(reinterpret_cast<const void *>(
        reinterpret_cast<const CHashGeneric &>(entry).user_data0));
  return res;
}

extern "C" int64_t HashEntrySize2Cpp(const CHash &entry)
{
  return HashEntrySize2(entry);
}

extern "C" int64_t HashTableSize2Cpp(const CHashTable *table)
{
  if (!table)
    return 0;
  int64_t res=0;
  for (int64_t i=0;i<=table->mask;i++)
    for (auto *entry=table->body[i];entry;entry=entry->next)
      res+=HashEntrySize2(*entry);
  return res+MSize2(table->body)+MSize2(table);
}

bool MapFileWrite(const CHashTable &table, const char *name, uint8_t drv_let)
{
  auto *path = ExtDftCpp(name, "MAP.Z");
  auto *doc = path ? DocNewCpp(path, nullptr) : nullptr;
  Free(path);
  if (!doc)
    return false;
  doc->flags |= DOCF_NO_CURSOR;
  bool okay = true;
  for (int64_t i = 0; okay && i <= table.mask; ++i) {
    for (auto *entry = table.body[i]; okay && entry; entry = entry->next) {
      if (!(entry->type & HTG_SRC_SYM) || (entry->type & (HTF_PRIVATE | HTF_IMPORT)))
        continue;
      const auto *sym = reinterpret_cast<const CHashSrcSym *>(entry);
      if (!sym->src_link)
        continue;
      auto *link = StrNew(sym->src_link, CurrentTask()->data_heap);
      if (!link) {
        okay = false;
        break;
      }
      if (drv_let && StrLen(link) >= 4)
        link[3] = drv_let;
      const auto *dbg_info = static_cast<const CDbgInfo *>(sym->dbg_info);
      auto *heap = CurrentTask()->data_heap;
      CDocBin *bin = nullptr;
      if (dbg_info) {
        const auto alloc_size = MSize(dbg_info);
        const auto size =
            alloc_size >= offsetof(CDbgInfo, body) ? dbg_info->Size() : 0;
        if (alloc_size < offsetof(CDbgInfo, body) || size > alloc_size ||
            size > UINT32_MAX)
          PutS("Corrupt Map Entry\n");
        else if (size) {
          bin = reinterpret_cast<CDocBin *>(CAlloc(sizeof(CDocBin), heap));
          if (bin)
            bin->data = MAlloc(size, heap);
          if (!bin || !bin->data) {
            Free(bin);
            Free(link);
            okay = false;
            break;
          }
          MemCpy(bin->data, dbg_info, size);
          bin->size = size;
          bin->num = doc->cur_bin_num++;
          bin->use_cnt = 1;
          bin->last = doc->bin_head.last;
          bin->next = &doc->bin_head;
          bin->last->next = bin;
          doc->bin_head.last = bin;
        }
      }
      const uint64_t args[]{reinterpret_cast<uintptr_t>(entry->str),
                            reinterpret_cast<uintptr_t>(link),
                            bin ? bin->num : 0};
      auto *line = bin ? MStrPrintCpp("$LK,\"%s\",A=\"%s\",BI=%d$\n", 3, args)
                       : MStrPrintCpp("$LK,\"%s\",A=\"%s\"$\n", 2, args);
      okay = line && DocPutS(*doc, line, StrLen(line));
      Free(line);
      Free(link);
    }
  }
  size_t size;
  auto *data = okay ? DocSaveCpp(doc, &size) : nullptr;
  okay = data && FileWriteCpp(doc->filename.name, data, size, 0, doc->file_attr);
  Free(data);
  DocDelCpp(doc);
  return okay;
}
