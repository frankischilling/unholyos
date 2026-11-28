#include "DolDoc/DolDoc.hpp"
#include "../Compiler/CompilerA.hpp"

extern "C" uint64_t HashValCpp(const CHash *entry);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

template <class... T>
static CDocEntryBase *RepPrint(CDoc &doc, const char *fmt, T... args)
{
  uint64_t values[]{uint64_t(args)..., 0};
  return DocPrintCpp(&doc, fmt, sizeof...(args), values);
}

static void RepString(CDoc &doc, const void *ptr, bool dynamic)
{
  if (dynamic) {
    auto *base = RepPrint(doc, "$DA-TRM-P+RD,LEN=64,A=\"%%40ts\"$\n");
    if (base && base->Type() == DOCT_DATA) {
      auto &entry = *reinterpret_cast<CDocEntry *>(base);
      entry.data = const_cast<uint8_t *>(static_cast<const uint8_t *>(ptr));
      DocDataFmt(doc, entry);
    }
  } else {
    char buf[41];
    auto *str = static_cast<const char *>(ptr);
    size_t len = 0;
    while (len < 40 && ChkPtr(str + len) && str[len]) {
      buf[len] = str[len];
      len++;
    }
    buf[len] = 0;
    RepPrint(doc, "%40ts\n", buf);
  }
}

static uint64_t RepValue(const void *ptr, size_t size, bool sign)
{
  uint64_t value = 0;
  MemCpy(&value, ptr, size);
  if (sign && size < 8) {
    unsigned shift = 64 - size * 8;
    value = int64_t(value << shift) >> shift;
  }
  return value;
}

static void RepScalar(CDoc &doc, void *ptr, uint8_t type, bool dynamic,
                       bool character = false)
{
  const char *fmt, *widget;
  auto size = TypeSize(static_cast<CRawType>(type));
  if (!size || !ChkPtrRange(ptr, size))
    return;
  if (character) {
    fmt = "%c\n";
    widget = "$DA-TRM+RD+UD,RT=U8,A=\"%%c\"$\n";
  } else {
    switch (type) {
    case RT_I8:
      fmt = "%02X ";
      widget = "$DA-TRM+RD+UD,RT=I8,A=\"%%02X\"$ ";
      break;
    case RT_U8:
      fmt = "%02X ";
      widget = "$DA-TRM+RD+UD,RT=U8,A=\"%%02X\"$ ";
      break;
    case RT_I16:
      fmt = "%04X ";
      widget = "$DA-TRM+RD+UD,RT=I16,A=\"%%04X\"$ ";
      break;
    case RT_U16:
      fmt = "%04X ";
      widget = "$DA-TRM+RD+UD,RT=U16,A=\"%%04X\"$ ";
      break;
    case RT_I32:
      fmt = "%08X ";
      widget = "$DA-TRM+RD+UD,RT=I32,A=\"%%08X\"$ ";
      break;
    case RT_U32:
      fmt = "%08X ";
      widget = "$DA-TRM+RD+UD,RT=U32,A=\"%%08X\"$ ";
      break;
    case RT_U64:
      fmt = "%08X ";
      widget = "$DA-TRM+RD+UD,RT=U64,A=\"%%08X\"$ ";
      break;
    case RT_F64:
      fmt = "%16g ";
      widget = "$DA-TRM+RD+UD,RT=F64,A=\"%%16g\"$ ";
      break;
    default:
      fmt = "%016X ";
      widget = "$DA-TRM+RD+UD,A=\"%%016X\"$ ";
    }
  }
  if (dynamic) {
    auto *base = RepPrint(doc, widget);
    if (base && base->Type() == DOCT_DATA) {
      auto &entry = *reinterpret_cast<CDocEntry *>(base);
      entry.data = static_cast<uint8_t *>(ptr);
      DocDataFmt(doc, entry);
    }
  } else
    RepPrint(doc, fmt, RepValue(ptr, size, !character && !(type & 1)));
}

bool ClassRep2(CDoc &doc, void *_d, const char *class_name,
               int64_t depth, int64_t max_depth, bool dynamic,
               uint32_t types, int64_t offset)
{
  if (depth >= max_depth)
    return true;
  auto *tmpc = class_name ? reinterpret_cast<CHashClass *>(
      HashFind(class_name, CurrentTask()->hash_table, types)) : nullptr;
  if (!tmpc || (tmpc->flags & CF_EXTERN)) {
    RepPrint(doc, "Class Not Found.\n");
    return false;
  }
  auto addr = reinterpret_cast<uintptr_t>(_d);
  if (!ChkPtr(_d) || !ChkPtr(reinterpret_cast<void *>(addr + tmpc->size))) {
    RepPrint(doc, "Bad Ptr:%016X\n", addr);
    return false;
  }
  if (tmpc->base_class &&
      !ClassRep2(doc, _d, tmpc->base_class->sym.hash.str, depth, max_depth,
                 dynamic, types, offset))
    return false;
  CDocLock lock(doc);
  RepPrint(doc, "Class:\"%s\"\n", class_name);
  for (auto *ml = tmpc->member_lst_and_root; ml; ml = ml->next) {
    auto *tmpc2 = ml->member_class;
    if (!tmpc2)
      continue;
    auto *ptr = reinterpret_cast<uint8_t *>(addr + ml->offset);
    RepPrint(doc, "%08X ", uintptr_t(ptr) + offset);
    auto stars = tmpc2->ptr_stars_cnt;
    while (tmpc2->fwd_class)
      tmpc2 = tmpc2->fwd_class;
    tmpc2 -= tmpc2->ptr_stars_cnt;
    bool byte = tmpc2->raw_type == RT_I8 || tmpc2->raw_type == RT_U8;
    if (tmpc2->sym.hash.type & HTT_INTERNAL_TYPE) {
      RepPrint(doc, "$GREEN$%-20ts:$FG$", ml->str);
      if (stars == 1 && byte) {
        if (ChkPtrRange(ptr, 8)) {
          auto *value = reinterpret_cast<const void *>(RepValue(ptr, 8, false));
          if (ChkPtr(value))
            RepString(doc, value, dynamic);
        }
      } else if (!stars) {
        auto j = ml->dim.total_cnt < 32 ? ml->dim.total_cnt : 32;
        if (byte) {
          if (j == 1)
            RepScalar(doc, ptr, RT_U8, dynamic, true);
          else
            RepString(doc, ptr, dynamic);
        }
        auto size = TypeSize(static_cast<CRawType>(tmpc2->raw_type));
        for (int64_t i = 0; size && i < j; i++)
          RepScalar(doc, ptr + i * size, tmpc2->raw_type, dynamic);
        if (j < ml->dim.total_cnt)
          RepPrint(doc, "...");
      } else if (ChkPtrRange(ptr, 8))
        RepPrint(doc, "%016X", RepValue(ptr, 8, false));
      RepPrint(doc, "\n");
    } else if (depth < 2) {
      auto value = stars && ChkPtrRange(ptr, 8) ? RepValue(ptr, 8, false) : 0;
      if (stars == 1 && !ChkPtr(reinterpret_cast<void *>(value)))
        RepPrint(doc, "%-20ts:%016X\n", ml->str, value);
      else {
        RepPrint(doc, "$TR,\"%s\"$\n", ml->str);
        RepPrint(doc, "$ID,2$");
        if (!stars)
          ClassRep2(doc, ptr, tmpc2->sym.hash.str, depth + 1, max_depth,
                    dynamic, HTT_CLASS, 0);
        else if (stars == 1)
          ClassRep2(doc, reinterpret_cast<void *>(value), tmpc2->sym.hash.str,
                    depth + 1, max_depth, dynamic, HTT_CLASS, 0);
        RepPrint(doc, "$ID,-2$");
      }
    } else
      RepPrint(doc, "%-20ts\n", ml->str);
  }
  return true;
}

extern "C" uint64_t ClassRep2Cpp(CDoc *doc, void *d, const char *class_name,
                                 int64_t depth, int64_t max_depth, uint64_t dynamic,
                                 uint32_t types, int64_t offset)
{
  return doc && ClassRep2(*doc, d, class_name, depth, max_depth,
                          dynamic, types, offset);
}

static void ClassRepDoc(void *d, const char *class_name, int64_t max_depth,
                        bool fun, int64_t offset, bool dynamic)
{
  bool raw = IsRawCpp();
  auto *doc = raw ? DocNewCpp(nullptr, nullptr) : DocPut();
  if (!doc)
    return;
  if (!raw)
    DocMaxCpp(INT64_MAX);
  ClassRep2(*doc, d, class_name, 0, max_depth, dynamic,
            fun ? HTT_FUN : HTT_CLASS, offset);
  RepPrint(*doc, "\n");
  DocRecalc(*doc);
  if (raw) {
    DocDump(*doc, 100000);
    DocDelCpp(doc);
  }
}

extern "C" void ClassRepCpp(void *d, const char *class_name, int64_t max_depth,
                            uint64_t fun, int64_t offset)
{
  ClassRepDoc(d, class_name, max_depth, fun, offset, false);
}

extern "C" void ClassRepDCpp(void *d, const char *class_name, int64_t max_depth,
                             uint64_t fun, int64_t offset)
{
  ClassRepDoc(d, class_name, max_depth, fun, offset, true);
}

static void UpdateRegVarImg(const CHashFun &fun, uint8_t *frame, CTask *task)
{
  for (auto *ml = fun.cls.member_lst_and_root; ml; ml = ml->next) {
    if (auto *reg = TaskRegAddr(task, ml->reg)) {
      auto *tmpc = ml->member_class;
      while (tmpc->fwd_class)
        tmpc = tmpc->fwd_class;
      MemCpy(frame + ml->offset, reg, tmpc->size);
    }
  }
}

extern "C" void FunRepCpp(const char *st, uint8_t *rbp, int64_t max_depth,
                           CTask *task)
{
  if (!st)
    return;
  auto *fun = reinterpret_cast<const CHashFun *>(
      HashFind(st, CurrentTask()->hash_table, HTT_FUN));
  if (!fun)
    return;
  if (rbp) {
    if (!task) {
      ClassRepCpp(rbp, st, max_depth, true, 0);
      return;
    }

    // Locals below RBP are followed by the saved frame and arguments.
    const auto local = fun->cls.size;
    const auto size = int64_t(fun->arg_cnt) * 8 - local + 16;
    auto *img = MAlloc(size, MemTaskHeap(nullptr));
    if (!img)
      return;
    MemCpy(img, rbp + local, size);
    auto *frame = img - local;
    UpdateRegVarImg(*fun, frame, task);
    const auto offset = reinterpret_cast<uintptr_t>(rbp) -
                        reinterpret_cast<uintptr_t>(frame);
    ClassRepCpp(frame, st, max_depth, true, static_cast<int64_t>(offset));
    Free(img);
    return;
  }

  for (auto *ml = fun->cls.member_lst_and_root; ml; ml = ml->next) {
    const auto name = reinterpret_cast<uintptr_t>(ml->str);
    if (0 <= ml->reg && ml->reg < REG_REGS_NUM) {
      const uint64_t args[]{uint64_t(ml->reg),
                            reinterpret_cast<uintptr_t>("ST_U64_REGS"), name};
      PrintCpp("%08Z %s\n", 3, args);
    } else {
      const uint64_t args[]{uint64_t(ml->offset), name};
      PrintCpp("%08tX %s\n", 2, args);
    }
  }
  const uint64_t size = fun->cls.size;
  PrintCpp("%08tX Stk Size\n", 1, &size);
}

extern "C" void UfCpp(const char *st)
{
  if (!st)
    return;
  const auto *sym = reinterpret_cast<const CHashSrcSym *>(
      HashFind(st, CurrentTask()->hash_table, HTT_FUN | HTT_EXPORT_SYS_SYM));
  if (!sym)
    return;
  if (sym->hash.type & HTT_FUN)
    FunRepCpp(st, nullptr, 2, nullptr);
  const auto *dbg_info = static_cast<const CDbgInfo *>(sym->dbg_info);
  if (dbg_info && dbg_info->min_line <= dbg_info->max_line) {
    const auto *body = reinterpret_cast<const uint32_t *>(
        reinterpret_cast<const uint8_t *>(dbg_info) + offsetof(CDbgInfo, body));
    const auto lines = size_t(dbg_info->max_line) - dbg_info->min_line + 1;
    const int64_t size = int64_t(body[lines]) - body[0];
    const auto *un = reinterpret_cast<const CHashExport *>(
        HashFind("Un", adam_task->hash_table, HTT_EXPORT_SYS_SYM));
    if (un)
      CallHolyC3(un->val, body[0], size, 64);
    const uint64_t size_arg = size;
    PrintCpp("Code Size:%04X\n", 1, &size_arg);
  } else {
    const auto *u = reinterpret_cast<const CHashExport *>(
        HashFind("U", adam_task->hash_table, HTT_EXPORT_SYS_SYM));
    if (u)
      CallHolyC3(u->val, HashValCpp(&sym->hash), 20, 64);
  }
}
