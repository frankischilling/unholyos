#include "DolDoc.hpp"
#include "../Menu.hpp"
#include "../Ctrls/CtrlsA.hpp"
#include "../../Compiler/CompilerA.hpp"

extern "C" void TermRightClickLinkHC();
extern "C" void InFileCpp(const char *filename);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);

void DocBorderStatus(CDoc &border, CDoc &doc, void (*callback)(),
                     const char *markup)
{
  if (auto *base = DocPutS(border, markup, StrLen(markup));
      base && (base->de_flags & DOCEF_TAG_CB)) {
    base->user_data = reinterpret_cast<uintptr_t>(&doc);
    reinterpret_cast<CDocEntry *>(base)->tag_cb =
        reinterpret_cast<uintptr_t>(callback);
  }
}

void DocBorderTitle(CDoc &doc, CTask &task, int64_t scroll_len, bool hold)
{
  const uint64_t args[]{reinterpret_cast<uintptr_t>(hold ? "+H" : ""),
                        STR_LEN - 1, uint64_t(scroll_len)};
  if (auto *base = DocPrintCpp(
          &doc, "$DA%s-TRM-P+BD+RD+CX+IV,LEN=%d,A=\"%%s...\",SCX=%d$", 3, args);
      base && base->Type() == DOCT_DATA) {
    auto &entry = *reinterpret_cast<CDocEntry *>(base);
    entry.data = task.task_title;
    DocDataFmt(doc, entry);
  }
}

extern "C" CDoc *DocBorderNewCpp(CDoc *pdoc)
{
  auto *task = CurrentTask();
  auto *bdoc = DocNewCpp(nullptr, task);
  if (!bdoc)
    return nullptr;
  bdoc->flags |= DOCF_BORDER_DOC;
  if (pdoc) {
    constexpr char right[] = "$CM+H+BY+RX+NC,-7,1$";
    constexpr char far_right[] = "$CM+H+BY+RX+NC,-18,1$";
    constexpr char status[] = "$TX+H+BD+TC,\" \"$";
    constexpr char more[] = "$TX+BD+TC,\"     \"$";
    DocPutS(*bdoc, right, sizeof(right) - 1);
    DocBorderStatus(*bdoc, *pdoc, EdFilterCBHC, status);
    DocBorderStatus(*bdoc, *pdoc, EdOverStrikeCBHC, status);
    DocBorderStatus(*bdoc, *pdoc, EdDollarCBHC, status);
    DocPutS(*bdoc, far_right, sizeof(far_right) - 1);
    DocBorderStatus(*bdoc, *pdoc, EdMoreCBHC, more);
    DocBorderStatus(*bdoc, *pdoc, EdDollarTypeCBHC, status);
  }
  constexpr char top[] = "$CM+H+TY+NC,0,-1$";
  DocPutS(*bdoc, top, sizeof(top) - 1);
  DocBorderTitle(*bdoc, *task, 15, true);
  const uint64_t address = reinterpret_cast<uintptr_t>(task);
  DocPrintCpp(bdoc, "$CM+H+NC,1,0$$TX+H+BD+IV,\"%X\"$", 1, &address);
  constexpr char controls[] = "$TX+H+RX+BD,\"[X]\"$$BK,1$"
                              "$TX+H+LX+BD,\"MENU\"$$BK,0$";
  DocPutS(*bdoc, controls, sizeof(controls) - 1);
  return bdoc;
}

extern "C" void DocTermNewCpp()
{
  auto *task = CurrentTask();
  auto *pdoc = DocNewCpp(nullptr, task);
  if (!pdoc)
    return;
  auto *bdoc = DocBorderNewCpp(pdoc);
  if (!bdoc) {
    DocDelCpp(pdoc);
    return;
  }
  pdoc->max_entries = 4096;
  pdoc->right_click_link = reinterpret_cast<uintptr_t>(TermRightClickLinkHC);
  pdoc->desc = 0x6D726554; // Term
  task->border_src = BDS_CUR_DRV;
  task->put_doc = task->display_doc = pdoc;
  task->border_doc = bdoc;
  constexpr char menu[] = "::/Doc/EdPullDown.DD";
  if (FileFindCpp(menu, nullptr, FUF_JUST_FILES))
    task->cur_menu = MenuFileCpp(menu, 0, task);
  WinScrollsInitCpp(task);
  RawCpp(false);
}

enum : int64_t
{
  RIGHT_INCLUDE,
  RIGHT_AINCLUDE,
  RIGHT_COPY,
  RIGHT_MOVE,
  RIGHT_DELETE,
  RIGHT_TYPE,
  RIGHT_ED,
  RIGHT_MOUNT,
  RIGHT_PLAIN,
  RIGHT_INFILE,
};

static int64_t PopUpTermRight(const char *header)
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  if (header)
    DocPutS(*doc, header, StrLen(header));
  const uint64_t args[]{
      reinterpret_cast<uintptr_t>(FILEMASK_TXT),
      reinterpret_cast<uintptr_t>(FILEMASK_DD),
      reinterpret_cast<uintptr_t>(FILEMASK_JIT),
      reinterpret_cast<uintptr_t>(FILEMASK_GR),
      RIGHT_INCLUDE,
      RIGHT_AINCLUDE,
      RIGHT_COPY,
      RIGHT_MOVE,
      RIGHT_DELETE,
      RIGHT_TYPE,
      RIGHT_ED,
      RIGHT_MOUNT,
      RIGHT_PLAIN,
      RIGHT_INFILE,
      uint64_t(DOCM_CANCEL),
  };
  DocPrintCpp(doc,
              "\n\nTXT=%s\nDD =%s\nJIT=%s\nGR =%s"
              "$CM+LX,1,3 $$BT,\"Include           JIT\",LE=%d$"
              "$CM+LX,25,0$$BT,\"Adam Include      JIT\",LE=%d$"
              "$CM+LX,1,3 $$BT,\"Copy                 \",LE=%d$"
              "$CM+LX,25,0$$BT,\"Move or Rename       \",LE=%d$"
              "$CM+LX,1,3 $$BT,\"Delete               \",LE=%d$"
              "$CM+LX,25,0$$BT,\"Type           TXT;GR\",LE=%d$"
              "$CM+LX,1,3 $$BT,\"DolDoc Edit        DD\",LE=%d$"
              "$CM+LX,25,0$$BT,\"Mount           ISO.C\",LE=%d$"
              "$CM+LX,1,3 $$BT,\"Plain Text Edit   TXT\",LE=%d$"
              "$CM+LX,25,0$$BT,\"Infile             IN\",LE=%d$"
              "$CM+LX,1,3 $$BT,\"Cancel               \",LE=%d$\n",
              sizeof(args) / sizeof(*args), args);
  const auto res = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return res;
}

extern "C" int64_t EdLeftClickLinkCpp(CDoc *doc, CDocEntryBase *entry)
{
  auto *st = DocEntryLinkCpp(doc, entry);
  if (!st)
    return 0;
  const bool popup = entry->de_flags & DOCEF_POPUP;
  DocUnlock(*doc);
  const auto res = popup ? PopUpEdCpp(st, nullptr, nullptr) : EdCpp(st, 0);
  Free(st);
  return res;
}

static bool TermRightCheck(const char *file, const char *mask,
                           const char *warning)
{
  if (!FileExtDot(file) || FilesFindMatch(file, mask))
    return true;
  const uint64_t arg = reinterpret_cast<uintptr_t>(warning);
  auto *header = MStrPrintCpp("$RED$$BK,1$WARNING:$FG$$BK,0$ %s\n\n", 1, &arg);
  const bool res = header && PopUpCancelOkCpp(header, nullptr);
  Free(header);
  return res;
}

extern "C" int64_t TermRightClickLinkCpp(CDoc *doc, CDocEntryBase *doc_e)
{
  bool send_new_line = false, res = false;
  auto *st2 = DocEntryLinkCpp(doc, doc_e);
  auto *st = DocLinkFileCpp(st2, nullptr);
  if (st) {
    DocUnlock(*doc);
    const auto action = PopUpTermRight(st);
    const uint64_t arg = reinterpret_cast<uintptr_t>(st);
    if (action >= 0)
      DocBottomCpp(doc);
    switch (action) {
    case RIGHT_INCLUDE:
    case RIGHT_AINCLUDE:
      if (!TermRightCheck(st, FILEMASK_JIT, "Not .HC File")) {
        send_new_line = true;
        break;
      }
      if (action == RIGHT_INCLUDE) {
        PrintCpp("#include \"%s\";\n$PT$$FG$$BG$", 1, &arg);
        WinZBufUpdateCpp();
        const auto run = ExeFile(st, CCF_CMD_LINE);
        if (run.exception) {
          Free(st);
          Free(st2);
          RaiseHolyC(run.exception);
        }
      } else {
        PrintCpp("Adam(\"#include \\\"%s\\\"\" );\n$PT$$FG$$BG$", 1, &arg);
        WinZBufUpdateCpp();
        AdamFileCpp(st, false);
      }
      res = true;
      break;
    case RIGHT_COPY:
    case RIGHT_MOVE: {
      CEdFileName fn{};
      if (StrLen(st) < sizeof(fn.name)) {
        StrCpyCpp(fn.name, st);
        if (DocFileNameForm(fn)) {
          res = action == RIGHT_COPY ? CopyCpp(st, fn.name)
                                     : MoveCpp(st, fn.name);
          break;
        }
      }
      send_new_line = true;
      break;
    }
    case RIGHT_DELETE:
      res = DelCpp(st, false, false, true);
      break;
    case RIGHT_TYPE:
      res = TypeCpp(st, 1);
      break;
    case RIGHT_ED:
      if (!TermRightCheck(st, FILEMASK_DD, "Not DolDoc File")) {
        send_new_line = true;
        break;
      }
      PrintCpp("Ed(\"%s\");\n$PT$$FG$$BG$", 1, &arg);
      res = EdCpp(st, 0);
      break;
    case RIGHT_MOUNT:
      if (!TermRightCheck(st, "*.ISO.C", "Not .ISO.C File")) {
        send_new_line = true;
        break;
      }
      PrintCpp("MountFile(\"%s\");\n$PT$$FG$$BG$", 1, &arg);
      WinZBufUpdateCpp();
      MountFileCpp(st);
      res = true;
      break;
    case RIGHT_PLAIN:
      PrintCpp("Plain(\"%s\");\n$PT$$FG$$BG$", 1, &arg);
      res = PlainCpp(st, 0);
      break;
    case RIGHT_INFILE:
      if (!TermRightCheck(st, "*.IN*", "Not .IN File")) {
        send_new_line = true;
        break;
      }
      PrintCpp("InFile(\"%s\");\n$PT$$FG$$BG$", 1, &arg);
      WinZBufUpdateCpp();
      InFileCpp(st);
      res = true;
      break;
    default:
      send_new_line = true;
    }
    Free(st);
  } else
    send_new_line = true;
  Free(st2);
  DocBottomCpp(doc);
  PutS(send_new_line ? "$PT$$FG$$BG$\n" : "$PT$$FG$$BG$");
  return res;
}
