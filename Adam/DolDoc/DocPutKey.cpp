#include "DolDoc.hpp"
#include "../AutoComplete/AutoComplete.hpp"
#include "../God/GodBible.hpp"
#include "../God/GodDoodle.hpp"
#include "../God/GodSong.hpp"

static constexpr int64_t CH_CTRLC = 3, CH_CTRLF = 6, CH_CTRLG = 7,
                         CH_CTRLL = 12, CH_CTRLR = 18, CH_CTRLV = 22, CH_CTRLX = 24;

static bool DocACKey(int64_t ch, int64_t sc)
{
  auto key = uint8_t(sc);
  return !ch && (sc & (SCF_CTRL | SCF_ALT)) == SCF_CTRL && SC_F1 <= key &&
         key <= SC_F10;
}

static bool DocACDigit(int64_t ch, int64_t sc)
{
  return '0' <= ch && ch <= '9' && (sc & (SCF_CTRL | SCF_ALT)) == SCF_CTRL;
}

static void DocKeyDescription(int64_t ch, int64_t sc)
{
  const char *desc = nullptr;
  const bool ctrl = sc & SCF_CTRL, shift = sc & SCF_SHIFT;
  if (sc & SCF_ALT) {
    if (ch == CH_BACKSPACE && !ctrl && !shift)
      SetKeyDescription("Edit/Undo");
    return;
  }
  if (!ctrl && ch >= 0 && ch <= UINT8_MAX &&
      (char_bmp_printable[ch / 32] & (1U << (ch % 32)))) {
    auto *name = Char2KeyNameCpp(ch, false);
    const uint64_t arg = reinterpret_cast<uintptr_t>(name);
    auto *text = name ? MStrPrintCpp("Char  /'%s'", 1, &arg) : nullptr;
    if (text)
      SetKeyDescription(text);
    Free(text);
    Free(name);
    return;
  }
  if (ch == CH_BACKSPACE && !shift)
    desc = "Char  /Back Space";
  else if (DocACKey(ch, sc))
    desc = shift ? "Cmd /Src Code of Sym" : "Edit/Autocomplete Sym";
  else if (DocACDigit(ch, sc))
    desc = shift ? "Cmd /Word Definition" : "Edit/Autocomplete Word";
  else if (!shift && ch == CH_CTRLC)
    desc = "Edit/Copy to Clip";
  else if (!shift && ch == CH_CTRLF)
    desc = "Edit/Find & Replace";
  else if (!shift && ch == CH_CTRLG)
    desc = "Edit/GoTo Line Num";
  else if (shift && ch == CH_CTRLL)
    desc = "Cmd /Code Tools";
  else if (ctrl && (ch == '[' || ch == ']'))
    desc = shift ? "Edit/GoTo matching brace" : "Edit/GoTo matching bracket";
  else if (!shift && ch == CH_CTRLR)
    desc = "Cmd /Sprite Graphic Resource";
  else if (!shift && ch == CH_CTRLV)
    desc = "Edit/Paste Clip";
  else if (!shift && ch == CH_CTRLX)
    desc = "Edit/Cut To Clip";
  else if (!ch)
    switch (uint8_t(sc)) {
    case SC_F1:
      if (!ctrl)
        desc = shift ? "Cmd /About" : "Cmd /Help";
      break;
    case SC_F2:
      if (!ctrl)
        desc = shift ? "Edit/Play Macro" : "Edit/Macro";
      break;
    case SC_F3:
      if (!ctrl)
        desc = shift ? "Edit/Find Last" : "Edit/Find Next";
      break;
    case SC_F6:
      if (!ctrl)
        desc = shift ? "Cmd /God Doodle" : "Cmd /God Song";
      break;
    case SC_F7:
      if (!ctrl)
        desc = shift ? "Cmd /God Passage" : "Cmd /God Word";
      break;
    case SC_CURSOR_LEFT:
      desc = ctrl ? "Edit/GoTo Start of Line" :
             shift ? "Edit/Cursor Left, Sel" : "Edit/Cursor Left";
      break;
    case SC_CURSOR_RIGHT:
      desc = ctrl ? "Edit/GoTo End of Line" :
             shift ? "Edit/Cursor Right, Sel" : "Edit/Cursor Right";
      break;
    case SC_CURSOR_DOWN:
      desc = shift ? "Edit/Cursor Down, Sel" : "Edit/Cursor Down";
      break;
    case SC_CURSOR_UP:
      if (!ctrl) {
        desc=shift ? "Edit/Cursor Up, Sel" : "Edit/Cursor Up";
        break;
      }
      [[fallthrough]];
    case SC_HOME:
      if (!ctrl || uint8_t(sc)==SC_CURSOR_UP)
        desc=shift ? "Edit/GoTo Top of Doc, Sel" : "Edit/GoTo Top of Doc";
      break;
    case SC_END: desc = "Edit/GoTo Doc End"; break;
    case SC_DELETE:
      if (!ctrl)
        desc = shift ? "Edit/Cut To Clip" : "Char  /Delete";
      break;
    case SC_INS:
      if (!(shift && ctrl))
        desc = shift ? "Edit/Paste Clip" :
               ctrl ? "Edit/Copy to Clip" : "Edit/Toggle Overstrike";
      break;
    }
  if (desc)
    SetKeyDescription(desc);
}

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
  }
  if (sc & SCF_KEY_DESC) {
    DocKeyDescription(ch, sc);
    return;
  }
  if (sc & SCF_ALT) {
    if (ch == CH_BACKSPACE && !(sc & (SCF_CTRL | SCF_SHIFT | SCF_KEY_UP)))
      DocUndoRestore(*doc);
    return;
  }
  if (DocACKey(ch, sc)) {
    if (AutoCompleteCpp(true)) {
      auto choice = uint8_t(sc) - SC_F1 + 1;
      if (sc & SCF_SHIFT)
        ACMan(choice, CurrentTask());
      else
        ACFillIn(choice);
    }
    return;
  }
  if (DocACDigit(ch, sc)) {
    if (AutoCompleteCpp(true)) {
      if (sc & SCF_SHIFT)
        ACDDef(ch - '0', CurrentTask());
      else
        ACDFillin(ch - '0');
    }
    return;
  }
  if (!ch && uint8_t(sc) == SC_F1 &&
      !(sc & (SCF_CTRL | SCF_ALT | SCF_KEY_DESC))) {
    EdCpp(sc & SCF_SHIFT ? "::/Doc/AboutTempleOS.DD.Z" : "::/Doc/HelpIndex.DD.Z", 0);
    return;
  }
  if (!ch && uint8_t(sc) == SC_F2 && !(sc & (SCF_CTRL | SCF_ALT | SCF_KEY_UP))) {
    const bool unlock = DocUnlock(*doc);
    if (sc & SCF_SHIFT) {
      auto *task = __atomic_load_n(&sys_macro_task, __ATOMIC_ACQUIRE);
      if (TaskValidateCpp(task))
        PostMsgWaitCpp(task, MSG_KEY_DOWN_UP, CH_SHIFT_ESC, 0, 0);
      SysMacroStripKeyCpp(&sys_macro_head, ch, sc);
      PlaySysMacroCpp(1);
    } else {
      EdMacroUtilCpp();
    }
    if (unlock)
      DocLock(*doc);
    return;
  }
  if (!ch && uint8_t(sc) == SC_F6 &&
      !(sc & (SCF_CTRL | SCF_ALT | SCF_KEY_UP))) {
    if (sc & SCF_SHIFT) {
      const bool unlock = DocUnlock(*doc);
      GodDoodleCpp(nullptr);
      if (unlock)
        DocLock(*doc);
    } else
      GodSongCpp();
    return;
  }
  if (!ch && uint8_t(sc) == SC_F7 &&
      !(sc & (SCF_CTRL | SCF_ALT | SCF_KEY_UP))) {
    FifoFlush(*god.fifo);
    GodBitsInsCpp(GOD_GOOD_BITS, KbdMsEvtTimeCpp() >> GOD_BAD_BITS);
    if (sc & SCF_SHIFT)
      GodBiblePassageCpp(20);
    else
      GodWordCpp(17);
    return;
  }
  if (!(sc & (SCF_ALT | SCF_SHIFT | SCF_KEY_UP))) {
    if (ch == CH_CTRLF) {
      EdFindReplace(*doc);
      return;
    }
    if (ch == CH_CTRLG) {
      EdGoToLine(*doc);
      return;
    }
    if (ch == CH_CTRLR) {
      const bool unlock = DocUnlock(*doc);
      DocSpriteResourceCpp(doc);
      if (unlock)
        DocLock(*doc);
      return;
    }
  }
  if (ch == CH_CTRLL && (sc & SCF_SHIFT) && !(sc & SCF_KEY_UP)) {
    const bool unlock = DocUnlock(*doc);
    EdCodeToolsCpp(doc);
    if (unlock)
      DocLock(*doc);
    return;
  }
  CDocLock lock(*doc);
  if (sc & (SCF_ALT | SCF_KEY_DESC))
    return;
  const bool ctrl = sc & SCF_CTRL, shift = sc & SCF_SHIFT;
  const auto key = sc & 0x7F;
  if (!(sc & SCF_KEY_UP)) {
    if ((!shift && ch == CH_CTRLC) || (!ch && key == SC_INS && ctrl && !shift)) {
      ClipCopyCpp(doc);
      return;
    }
    if ((!shift && ch == CH_CTRLX) || (!ch && key == SC_DELETE && shift && !ctrl)) {
      ClipCutCpp(doc);
      return;
    }
    if ((!shift && ch == CH_CTRLV) || (!ch && key == SC_INS && shift && !ctrl)) {
      ClipPasteCpp(doc);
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
  }
  if ((doc->flags & DOCF_FORM) && DocFormKey(*doc, ch, sc))
    return;
  if (!ch) {
    switch (sc & 0x7F) {
    case SC_CURSOR_LEFT:  EdCursorLeft(*doc, sc); break;
    case SC_CURSOR_RIGHT: EdCursorRight(*doc, sc); break;
    case SC_CURSOR_DOWN:  EdLineDown(*doc, sc); break;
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
    case SC_END: DocBottomCpp(doc); break;
    case SC_DELETE:
      if (!ctrl && !shift)
        EdCharDel(*doc);
      break;
    case SC_INS:
      if (!ctrl && !shift)
        doc->flags ^= DOCF_OVERSTRIKE;
      break;
    }
    return;
  }
  if (ch == CH_BACKSPACE) {
    if (sc & SCF_SHIFT)
      return;
    DocCaptureUndo(*doc);
    auto *entry = doc->cur_entry;
    auto col = doc->cur_col;
    EdCursorLeft(*doc, sc & ~SCF_CTRL);
    if (entry != doc->cur_entry || col != doc->cur_col)
      EdCharDel(*doc);
    return;
  }
  if (ch == CH_ESC || ch == CH_SHIFT_ESC) {
    doc->flags &= ~DOCF_IN_DOLLAR;
    doc->dollar_buf_ptr = 0;
    return;
  }
  if (ch < ' ' && ch != '\n' && ch != '\t')
    return;
  if (EdCharIns(*doc, ch, sc))
    return;
  const char text[]{static_cast<char>(ch), 0};
  DocPutS(*doc, text, StrLen(text));
}

extern "C" bool KDDocPutKeyCpp(int64_t ch, int64_t sc)
{
  if (auto *doc = DocPut())
    DocPutKeyCpp(doc, ch, sc);
  return false;
}
