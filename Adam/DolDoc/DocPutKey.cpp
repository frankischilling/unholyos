#include "DocPutKey.hpp"
#include "../AutoComplete/AutoComplete.hpp"
#include "../God/GodBible.hpp"
#include "../God/GodDoodle.hpp"
#include "../God/GodSong.hpp"

extern "C" int64_t DocMenuCpp(CDoc *doc, int64_t dof_flags);
extern "C" char *DirFileCpp(const char *dirname, const char *name,
                            const char *extension);

static int64_t EdPageRow(const CDoc &doc)
{
  auto *entry=doc.cur_entry;
  if (entry->Type()==DOCT_HEX_ED) {
    auto width=reinterpret_cast<const CDocEntry *>(entry)->hex_ed_width;
    if (width>0)
      return entry->y+doc.cur_col/3/width;
  }
  return entry->y;
}

static void EdPage(CDoc &doc,int64_t sc,bool down)
{
  if (!doc.win_task)
    return;
  auto *head=&doc.head;
  const auto rows=doc.win_task->win_height-1;
  const auto target=EdPageRow(doc)+(down ? rows : -rows);
  while (down ? doc.cur_entry!=head && EdPageRow(doc)<target :
         doc.cur_entry->last!=head && EdPageRow(doc)>target &&
         doc.cur_entry->y!=head->next->y) {
    auto *entry=doc.cur_entry;
    const auto col=doc.cur_col;
    if (down)
      EdLineDown(doc,sc);
    else
      EdLineUp(doc,sc);
    if (entry==doc.cur_entry && (entry->Type()!=DOCT_HEX_ED || col==doc.cur_col))
      break;
  }
}

static bool DocFormatKey(CDoc &doc,int64_t ch,int64_t sc)
{
  const bool shift=sc&SCF_SHIFT;
  constexpr auto script_modes=DOCF_SUPERSCRIPT_MODE|DOCF_SUBSCRIPT_MODE;
  uint64_t script=doc.flags&script_modes;
  const char *command,*desc;
  switch (ch) {
  case CH_CTRLI:
    if (!(sc&SCF_CTRL))
      return false;
    if (uint8_t(sc)==SC_TAB)
      return true;
    command=shift ? "$ID,-2$" : "$ID,2$";
    desc=shift ? "Dol /Unindent 2" : "Dol /Indent 2";
    break;
  case CH_CTRLK:
    command=shift ? "$BK,0$" : "$BK,1$";
    desc=shift ? "Dol /Blinking Text Off" : "Dol /Blinking Text On";
    break;
  case CH_CTRLP:
    if (script) {
      command="$SY,0$";
      desc="Dol /Toggle Super or Sub script";
      script=0;
    } else if (shift) {
      command="$SY,3$";
      desc="Dol /Toggle Subscript";
      script=DOCF_SUBSCRIPT_MODE;
    } else {
      command="$SY,-3$";
      desc="Dol /Toggle Superscript";
      script=DOCF_SUPERSCRIPT_MODE;
    }
    break;
  case CH_CTRLU:
    command=shift ? "$UL,0$" : "$UL,1$";
    desc=shift ? "Dol /Underline Off" : "Dol /Underline On";
    break;
  case CH_CTRLW:
    command=shift ? "$WW,0$" : "$WW,1$";
    desc=shift ? "Dol /Word Wrap Off" : "Dol /Word Wrap On";
    break;
  case CH_CTRLZ:
    command=shift ? "$IV,0$" : "$IV,1$";
    desc=shift ? "Dol /Inverted Text Off" : "Dol /Inverted Text On";
    break;
  default:
    return false;
  }
  if (sc&SCF_KEY_DESC)
    SetKeyDescription(desc,reinterpret_cast<uintptr_t>(DocPutKeyCpp));
  else {
    DocPutS(doc,command,StrLen(command));
    if (ch==CH_CTRLP)
      doc.flags=(doc.flags&~script_modes)|script;
  }
  return true;
}

static void DocKeyDispatch(CDoc *doc, int64_t ch, int64_t sc);

extern "C" void DocPutKeyCpp(CDoc *doc, int64_t ch, int64_t sc)
{
  if (!doc)
    doc = DocPut();
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  if (doc->user_put_key &&
      CallHolyC4(doc->user_put_key, reinterpret_cast<uintptr_t>(doc),
                 reinterpret_cast<uintptr_t>(doc->user_put_data), ch, sc))
    return;
  {
    CDocLock lock(*doc);
    if (!DocCleanScanCode(uint8_t(sc)))
      doc->flags |= DOCF_UNDO_DIRTY;
    DocCaptureUndo(*doc);
    DocKeyDispatch(doc, ch, sc);
  }
  if (!(doc->flags & DOCF_DONT_SWAP_OUT))
    _YIELD();
}

static void DocKeyDispatch(CDoc *doc, int64_t ch, int64_t sc)
{
  if (CH_CTRLI <= ch && ch <= CH_CTRLZ && !(sc & SCF_ALT) &&
      DocFormatKey(*doc, ch, sc))
    return;
  if ((sc & SCF_KEY_DESC) ||
      (ch == CH_CTRLF &&
       (sc & (SCF_CTRL | SCF_ALT | SCF_SHIFT)) == (SCF_CTRL | SCF_SHIFT))) {
    DocKeyCommandCpp(ch, sc);
    return;
  }
  if (sc & SCF_ALT) {
    if (ch == CH_BACKSPACE && !(sc & (SCF_CTRL | SCF_SHIFT)))
      DocUndoRestore(*doc);
    return;
  }
  const bool ctrl = sc & SCF_CTRL, shift = sc & SCF_SHIFT;
  const auto key = uint8_t(sc);
  if (DocACKey(ch, sc)) {
    DocUnlock(*doc);
    if (AutoCompleteCpp(true)) {
      auto choice = key - SC_F1 + 1;
      if (sc & SCF_SHIFT)
        ACMan(choice, CurrentTask());
      else
        ACFillIn(choice);
    }
    DocLock(*doc);
    return;
  }
  if (DocACDigit(ch, sc)) {
    if (AutoCompleteCpp(true)) {
      DocUnlock(*doc);
      if (sc & SCF_SHIFT)
        ACDDef(ch - '0', CurrentTask());
      else
        ACDFillin(ch - '0');
      DocLock(*doc);
    }
    return;
  }
  if (!ch && key == SC_F1 && !ctrl) {
    EdCpp(sc & SCF_SHIFT ? "::/Doc/AboutTempleOS.DD.Z"
                         : "::/Doc/HelpIndex.DD.Z",
          0);
    return;
  }
  if (!ch && key == SC_F2 && !ctrl) {
    DocUnlock(*doc);
    if (sc & SCF_SHIFT) {
      auto *task = __atomic_load_n(&sys_macro_task, __ATOMIC_ACQUIRE);
      if (TaskValidateCpp(task))
        PostMsgWaitCpp(task, MSG_KEY_DOWN_UP, CH_SHIFT_ESC, 0, 0);
      SysMacroStripKeyCpp(&sys_macro_head, ch, sc);
      PlaySysMacroCpp(1);
    } else {
      EdMacroUtilCpp();
    }
    DocLock(*doc);
    return;
  }
  if (!ch && key == SC_F4 && !ctrl) {
    DocUnlock(*doc);
    auto *name = DocPickNameCpp(sc & SCF_SHIFT);
    DocLock(*doc);
    if (name) {
      DocPrintPartialData(*doc, name);
      Free(name);
    }
    return;
  }
  if (!ch && key == SC_F5 && !ctrl) {
    char *name;
    if (auto *link = DocEntryLinkCpp(doc, doc->cur_entry)) {
      name = DocLinkFileCpp(link, nullptr);
      Free(link);
    } else {
      DocWriteCpp(doc, false);
      name = StrNew(doc->filename.name, CurrentTask()->data_heap);
    }
    if (auto *run = DirFileCpp(name, "Run", "HC.Z")) {
      if (FileFindCpp(run, nullptr, 0)) {
        Free(name);
        name = run;
      } else {
        Free(run);
      }
    }
    if (name) {
      if (sc & SCF_SHIFT)
        AdamFileCpp(name, true);
      else
        PopUpFileCpp(name, true, nullptr, nullptr);
      Free(name);
    }
    return;
  }
  if (!ch && key == SC_F6 && !ctrl) {
    if (sc & SCF_SHIFT) {
      DocUnlock(*doc);
      GodDoodleCpp(nullptr);
      DocLock(*doc);
    } else
      GodSongCpp();
    return;
  }
  if (!ch && key == SC_F7 && !ctrl) {
    FifoFlush(*god.fifo);
    GodBitsInsCpp(GOD_GOOD_BITS, KbdMsEvtTimeCpp() >> GOD_BAD_BITS);
    if (sc & SCF_SHIFT)
      GodBiblePassageCpp(20);
    else
      GodWordCpp(17);
    return;
  }
  if (!shift) {
    if (ch == CH_CTRLF) {
      EdFindReplace(*doc);
      return;
    }
    if (ch == CH_CTRLG) {
      EdGoToLine(*doc);
      return;
    }
    if (ch == CH_CTRLR && !(doc->flags & (DOCF_FORM | DOCG_PLAIN))) {
      DocUnlock(*doc);
      DocSpriteResourceCpp(doc);
      DocLock(*doc);
      return;
    }
  }
  if (ch == CH_CTRLL) {
    DocUnlock(*doc);
    if (sc & SCF_SHIFT)
      EdCodeToolsCpp(doc);
    else
      EdInsWidgetWizCpp(doc);
    DocLock(*doc);
    return;
  }
  if (ch == CH_CTRLM && ctrl) {
    if (sc & SCF_SHIFT) {
      EdCpp("~/PersonalNotes.DD.Z", 0);
    } else if (auto *menu = DocReadCpp("~/PersonalMenu.DD.Z", 0)) {
      DocMenuCpp(menu, 0);
      DocDelCpp(menu);
    }
    return;
  }
  if (!ch && key == SC_DELETE && !ctrl && !shift) {
    EdCharDel(*doc);
    return;
  }
  if (ch==CH_BACKSPACE) {
    if (shift)
      return;
    DocCaptureUndo(*doc);
    auto *entry=doc->cur_entry;
    if (doc->cur_col<=int64_t(entry->min_col)) {
      entry=entry->last;
      if (entry!=&doc->head && entry->Type()==DOCT_SOFT_NEW_LINE)
        entry=entry->last;
      if (entry==&doc->head || entry->Type()==DOCT_PMT) {
        doc->cur_entry=entry->next;
        doc->cur_col=doc->cur_entry->min_col;
        return;
      }
      doc->cur_entry=entry;
      doc->cur_col=entry->max_col-(entry->max_col>entry->min_col);
    } else
      doc->cur_col--;
    EdCharDel(*doc);
    return;
  }
  if (!shift && ch == CH_CTRLA) {
    if (DocWriteCpp(doc, true)) {
      if (auto *name = FileNameAbs(doc->filename.name, *CurrentTask())) {
        DirContextDelCpp(doc->filename.dirc, true);
        doc->filename.dirc = DirContextNewCpp(name, false, false, false);
        Free(name);
      }
    }
    return;
  }
  if (!shift && ch == CH_CTRLB) {
    if (auto *task = doc->win_task)
      WinBorderCpp(!!(task->display_flags & DISPLAYF_NO_BORDER), task);
    return;
  }
  if ((!shift && ch == CH_CTRLC) || (!ch && key == SC_INS && ctrl && !shift)) {
    ClipCopyCpp(doc);
    return;
  }
  if (!shift && ch == CH_CTRLD) {
    DocUnlock(*doc);
    DocKeyCommandCpp(ch, sc);
    DocLock(*doc);
    return;
  }
  if ((!shift && ch == CH_CTRLX) ||
      (!ch && key == SC_DELETE && shift && !ctrl)) {
    ClipCutCpp(doc);
    return;
  }
  if ((!shift && ch == CH_CTRLV) || (!ch && key == SC_INS && shift && !ctrl)) {
    ClipPasteCpp(doc);
    return;
  }
  if (ch == CH_CTRLO) {
    DocCollapseCpp(shift, doc);
    return;
  }
  if (ch == CH_CTRLS) {
    if (shift)
      __atomic_fetch_xor(&doc->flags, DOCF_AUTO_SAVE, __ATOMIC_SEQ_CST);
    else
      DocWriteCpp(doc, false);
    return;
  }
  if (ctrl && ch == CH_CTRLT) {
    DocPlainToggleCpp(doc, shift);
    return;
  }
  if (!shift && ch == CH_CTRLY) {
    EdLineDel(*doc);
    return;
  }
  if (!ch && key == SC_F3 && !ctrl) {
    doc->find_replace->scan_fwd = !shift;
    EdFindNextCpp(doc);
    return;
  }
  if (ctrl && (ch == '[' || ch == ']')) {
    const bool fwd = ch == ']';
    const uint8_t open = shift ? '{' : '[', close = shift ? '}' : ']';
    EdFindPairedCpp(doc, fwd ? open : close, fwd ? close : open, fwd, false);
    return;
  }
  if ((doc->flags & DOCF_FORM) &&
      !(ch=='$' && !ctrl && !(doc->flags&DOCG_PLAIN)) &&
      !(ch=='\n' && (!sc || ctrl)) &&
      DocFormKey(*doc, ch, sc))
    return;
  if (!ch) {
    switch (key) {
    case SC_CURSOR_LEFT:  EdCursorLeft(*doc, sc); break;
    case SC_CURSOR_RIGHT: EdCursorRight(*doc, sc); break;
    case SC_CURSOR_DOWN:
      if (!ctrl) {
        EdLineDown(*doc,sc);
        break;
      }
      [[fallthrough]];
    case SC_END:
      if (!ctrl || key==SC_CURSOR_DOWN) {
        auto *head=&doc->head;
        while (doc->cur_entry!=head) {
          auto *entry=doc->cur_entry;
          entry->type=(entry->type&~ATTRF_SEL)|(shift ? ATTRF_SEL : 0);
          doc->cur_entry=entry->next;
        }
        doc->cur_col=doc->cur_entry->min_col;
        DocFormBwd(*doc);
      }
      break;
    case SC_CURSOR_UP:
      if (!ctrl) {
        EdLineUp(*doc,sc);
        break;
      }
      [[fallthrough]];
    case SC_HOME:
      if (!ctrl || key==SC_CURSOR_UP) {
        auto *head=&doc->head,*entry=doc->cur_entry;
        if (entry==head)
          entry=head->last;
        for (;entry!=head;entry=entry->last)
          entry->type=(entry->type&~ATTRF_SEL)|(shift ? ATTRF_SEL : 0);
        doc->cur_entry=head->next;
        doc->cur_col=doc->cur_entry->min_col;
        DocFormFwd(*doc);
      }
      break;
    case SC_PAGE_DOWN:
    case SC_PAGE_UP:
      if (!ctrl)
        EdPage(*doc,sc,key==SC_PAGE_DOWN);
      break;
    case SC_INS:
      if (!ctrl && !shift)
        doc->flags ^= DOCF_OVERSTRIKE;
      break;
    }
    return;
  }
  if (ch == CH_ESC || ch == CH_SHIFT_ESC) {
    doc->flags &= ~DOCF_IN_DOLLAR;
    doc->dollar_buf_ptr = 0;
    return;
  }
  if (ch=='\n' || (!ctrl && uint64_t(ch)<=UINT8_MAX &&
                   (char_bmp_printable[ch/32] & (1U<<(ch%32)))))
    EdCharIns(*doc,ch,sc);
}

extern "C" bool KDDocPutKeyCpp(int64_t ch, int64_t sc)
{
  if (auto *doc = DocPut())
    DocPutKeyCpp(doc, ch, sc);
  return false;
}
