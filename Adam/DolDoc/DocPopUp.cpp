#include "DolDoc.hpp"

extern "C" int64_t AdamCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" int64_t PopUpCpp(const char *src, CTask *parent, CTask **popup);

extern "C" int64_t PopUp1Cpp(const char *b1, int64_t n1, const char *header,
                             const char *footer)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  if (header)
    DocPutS(*doc, header, StrLen(header));
  const int64_t l1 = StrLen(b1);
  const uint64_t args[]{uint64_t(-l1 / 2), reinterpret_cast<uintptr_t>(b1),
                         uint64_t(n1)};
  DocPrintCpp(doc, "$CM+CX,%d,4$$BT,\"%s\",LE=%d$\n", 3, args);
  if (footer)
    DocPutS(*doc, footer, StrLen(footer));
  const int64_t i = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return i;
}

extern "C" int64_t PopUp2Cpp(const char *b1, int64_t n1, const char *b2,
                            int64_t n2, const char *header, const char *footer)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  int64_t l1 = StrLen(b1), l2 = StrLen(b2), y;
  if (header) {
    DocPutS(*doc, header, StrLen(header));
    y = 4;
  } else {
    const uint64_t args[]{uint64_t(l1 + l2 + 10), reinterpret_cast<uintptr_t>("")};
    DocPrintCpp(doc, "%*s\n", 2, args);
    y = 3;
  }
  const int64_t x = -(l1 + l2 + 3) >> 1;
  const uint64_t args1[]{uint64_t(x), uint64_t(y),
                         reinterpret_cast<uintptr_t>(b1), uint64_t(n1)};
  const uint64_t args2[]{uint64_t(x + l1 + 6),
                         reinterpret_cast<uintptr_t>(b2), uint64_t(n2)};
  DocPrintCpp(doc, "$CM+CX,%d,%d$$BT,\"%s\",LE=%d$", 4, args1);
  DocPrintCpp(doc, "$CM+CX,%d,0$$BT,\"%s\",LE=%d$\n", 3, args2);
  if (footer)
    DocPutS(*doc, footer, StrLen(footer));
  const int64_t res = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return res;
}

extern "C" bool PopUpOkCpp(const char *header, const char *footer)
{
  return PopUp1Cpp("OKAY", 1, header, footer) > 0;
}

extern "C" bool PopUpCancelOkCpp(const char *header, const char *footer)
{
  return PopUp2Cpp("OKAY", 1, "CANCEL", 0, header, footer) > 0;
}

extern "C" int64_t AdamFileCpp(const char *filename, uint8_t warn_ext)
{
  auto *name = FileNameAbs(filename, *CurrentTask());
  auto *name2 = name ? ExtDftCpp(name, "HC.Z") : nullptr;
  int64_t res = 0;
  if (name2 &&
      (!warn_ext || FilesFindMatch(name2, FILEMASK_JIT) ||
       PopUpCancelOkCpp("$RED$$BK,1$WARNING:$FG$$BK,0$ Not .HC File\n\n",
                        nullptr))) {
    const uint64_t arg = reinterpret_cast<uintptr_t>(name2);
    res = AdamCpp("#include \"%s\";", 1, &arg);
  }
  Free(name2);
  Free(name);
  return res;
}

extern "C" int64_t PopUpFileCpp(const char *filename, uint8_t warn_ext,
                                CTask *parent, CTask **popup)
{
  auto *name = FileNameAbs(filename, *CurrentTask());
  auto *name2 = name ? ExtDftCpp(name, "HC.Z") : nullptr;
  int64_t res = 0;
  if (name2 &&
      (!warn_ext || FilesFindMatch(name2, FILEMASK_JIT) ||
       PopUpCancelOkCpp("$RED$$BK,1$WARNING:$FG$$BK,0$ Not .HC File\n\n",
                        nullptr))) {
    const uint64_t arg = reinterpret_cast<uintptr_t>(name2);
    auto *src = MStrPrintCpp(
        "\"$$WW+H,1$$\";In(\"ExeFile2(\\\"%s\\\",CCF_CMD_LINE);\\n\");"
        "UserTaskCont;", 1, &arg);
    if (src) {
      res = PopUpCpp(src, parent, popup);
      Free(src);
    }
  }
  Free(name2);
  Free(name);
  return res;
}

extern "C" int64_t PopUpRunFileCpp(const char *filename, int64_t ccf_flags,
                                   int64_t argc, const uint64_t *argv)
{
  auto *name = FileNameAbs(filename, *CurrentTask());
  auto *name2 = name ? ExtDftCpp(name, "HC.Z") : nullptr;
  int64_t res = 0;
  if (name2) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(name2), uint64_t(ccf_flags),
                          uint64_t(argc), reinterpret_cast<uintptr_t>(argv)};
    auto *src = MStrPrintCpp(
        "\"$$WW+H,1$$\";ExeFile2(\"%s\",0x%X);LastFun(0x%X,0x%X);", 4, args);
    if (src) {
      res = PopUpCpp(src, CurrentTask(), nullptr);
      Free(src);
    }
  }
  Free(name2);
  Free(name);
  return res;
}
