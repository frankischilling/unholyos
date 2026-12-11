#include "DocPutKey.hpp"
#include "../ABlkDev/FileMgr.hpp"
#include "../Opt/Utils/Find.hpp"

extern "C" void DocKeyCommandCpp(int64_t ch, int64_t sc)
{
  if (!(sc&SCF_KEY_DESC)) {
    if (ch==CH_CTRLD)
      FileMgrCpp(FM_NORMAL,nullptr);
    else if (ch==CH_CTRLF)
      FindWizCpp();
    return;
  }
  const char *desc = nullptr;
  const auto handler = reinterpret_cast<uintptr_t>(DocKeyCommandCpp);
  const bool ctrl = sc & SCF_CTRL, shift = sc & SCF_SHIFT;
  if (sc & SCF_ALT) {
    if (ch == CH_BACKSPACE && !ctrl && !shift)
      SetKeyDescription("Edit/Undo",handler);
    return;
  }
  if (!ctrl && ch >= 0 && ch <= UINT8_MAX &&
      (char_bmp_printable[ch / 32] & (1U << (ch % 32)))) {
    auto *name = Char2KeyNameCpp(ch, false);
    const uint64_t arg = reinterpret_cast<uintptr_t>(name);
    auto *text = name ? MStrPrintCpp("Char  /'%s'", 1, &arg) : nullptr;
    if (text)
      SetKeyDescription(text,handler);
    Free(text);
    Free(name);
    return;
  }
  if (ch == CH_BACKSPACE && !shift)
    desc = "Char  /Back Space";
  else if (ch == '\n')
    desc = shift ? "Char  /Return" : "Char  /Page Break";
  else if (DocACKey(ch, sc))
    desc = shift ? "Cmd /Src Code of Sym" : "Edit/Autocomplete Sym";
  else if (DocACDigit(ch, sc))
    desc = shift ? "Cmd /Word Definition" : "Edit/Autocomplete Word";
  else if (!shift && ch == CH_CTRLA)
    desc = "Edit/Save As";
  else if (!shift && ch == CH_CTRLB)
    desc = "Cmd /Toggle Border";
  else if (!shift && ch == CH_CTRLC)
    desc = "Edit/Copy to Clip";
  else if (!shift && ch == CH_CTRLD)
    desc = "Cmd /File Manager";
  else if (ch == CH_CTRLF)
    desc = shift ? "Cmd /Search Files" : "Edit/Find & Replace";
  else if (!shift && ch == CH_CTRLG)
    desc = "Edit/GoTo Line Num";
  else if (ch == CH_CTRLL)
    desc = shift ? "Cmd /Code Tools" : "Cmd /Insert Text Widgets Wizard";
  else if (ctrl && ch == CH_CTRLM)
    desc = shift ? "Cmd /Personal Notes" : "Cmd /Personal Menu";
  else if (ch == CH_CTRLO)
    desc = shift ? "Edit/Collapse" : "Edit/Uncolapse";
  else if (ctrl && (ch == '[' || ch == ']'))
    desc = shift ? "Edit/GoTo matching brace" : "Edit/GoTo matching bracket";
  else if (!shift && ch == CH_CTRLR)
    desc = "Cmd /Sprite Graphic Resource";
  else if (ch == CH_CTRLS)
    desc = shift ? "Edit/Toggle AutoSave" : "Edit/Save";
  else if (ctrl && ch == CH_CTRLT)
    desc = shift ? "Edit/Single Entry Toggle Plain Text" : "Edit/Toggle Plain Text Display";
  else if (!shift && ch == CH_CTRLV)
    desc = "Edit/Paste Clip";
  else if (!shift && ch == CH_CTRLX)
    desc = "Edit/Cut To Clip";
  else if (!shift && ch == CH_CTRLY)
    desc = "Edit/Delete Line";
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
    case SC_F4:
      if (!ctrl)
        desc = shift ? "Cmd /Insert Directory Name" : "Cmd /Insert FileName";
      break;
    case SC_F5:
      if (!ctrl)
        desc = shift ? "Cmd /Adam Include" : "Cmd /Run (Execute)";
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
      if (!ctrl) {
        desc=shift ? "Edit/Cursor Down, Sel" : "Edit/Cursor Down";
        break;
      }
      [[fallthrough]];
    case SC_END:
      if (!ctrl || uint8_t(sc)==SC_CURSOR_DOWN)
        desc=shift ? "Edit/GoTo Doc End, Sel" : "Edit/GoTo Doc End";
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
    case SC_PAGE_DOWN:
      if (!ctrl)
        desc=shift ? "Edit/Page Down, Sel" : "Edit/Page Down";
      break;
    case SC_PAGE_UP:
      if (!ctrl)
        desc=shift ? "Edit/Page Up, Sel" : "Edit/Page Up";
      break;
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
    SetKeyDescription(desc,handler);
}
