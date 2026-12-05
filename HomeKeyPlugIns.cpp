#include "Adam/DolDoc/DolDoc.hpp"
#include "Adam/God/GodBible.hpp"
#include "HomeSys.hpp"

extern "C" uint64_t RandU32Cpp();
extern "C" void TimeInsHC(), MyPutKeyHC(), MyPutSHC();

extern "C" void TimeInsCpp()
{
  const auto cdt = Now();
  const uint64_t args[]{cdt, cdt};
  auto *text = StrPrintJoin(nullptr, "$IV,1$----%D %T----$IV,0$\n", 2, args);
  PutS(text);
  Free(text);
}

extern "C" bool MyPutKeyCpp(int64_t ch, int64_t sc)
{
  if (!(sc & SCF_ALT) || (sc & SCF_CTRL))
    return false;
  const bool desc = sc & SCF_KEY_DESC;
  const auto handler = reinterpret_cast<uintptr_t>(MyPutKeyHC);
  const auto put = [&](const char *description, const char *text) {
    if (desc)
      SetKeyDescription(description, handler);
    else
      PutS(text);
  };
  switch (ch) {
  case 0:
    switch (static_cast<uint8_t>(sc)) {
    case SC_F1:
      if (sc & SCF_SHIFT)
        put("Dol /LTPURPLE", "$LTPURPLE$");
      else
        put("Dol /PURPLE", "$PURPLE$");
      return true;
    case SC_F2:
      if (sc & SCF_SHIFT)
        put("Dol /LTRED", "$LTRED$");
      else
        put("Dol /RED", "$RED$");
      return true;
    case SC_F3:
      if (sc & SCF_SHIFT)
        put("Dol /LTGREEN", "$LTGREEN$");
      else
        put("Dol /GREEN", "$GREEN$");
      return true;
    case SC_F4:
      if (sc & SCF_SHIFT)
        put("Dol /Default Color", "$FG$");
      else
        put("Dol /BLUE", "$BLUE$");
      return true;
    case SC_F7:
      if (!(sc & SCF_SHIFT)) {
        if (desc)
          SetKeyDescription("Cmd /TimeIns", handler);
        else
          TimeInsCpp();
      }
      return true;
    }
    break;
  case 'a':
    if (desc)
      SetKeyDescription("Cmd /AutoComplete On", handler);
    else
      AutoCompleteCpp(true);
    return true;
  case 'A':
    if (desc)
      SetKeyDescription("Cmd /AutoComplete Off", handler);
    else
      AutoCompleteCpp(false);
    return true;
  case 'h':
    if (desc)
      SetKeyDescription("Cmd /WinTileHorz", handler);
    else
      WinTileHorzCpp();
    return true;
  case 'm':
    if (desc)
      SetKeyDescription("Cmd /WinMax", handler);
    else {
      auto *task = CurrentTask();
      WinBorderCpp(false, task);
      WinMaxCpp(task);
    }
    return true;
  case 'v':
    if (desc)
      SetKeyDescription("Cmd /WinTileVert", handler);
    else
      WinTileVertCpp();
    return true;
  case 'l':
    if (desc)
      SetKeyDescription("Edit/Put Link to Cur Pos on Clip", handler);
    else {
      ClipDelCpp();
      auto *doc = DocPut();
      if (!doc || !doc->cur_entry)
        return true;
      auto *st1 = FileNameAbs(BIBLE_FILENAME, *CurrentTask());
      auto *st2 = FileNameAbs(doc->filename.name, *CurrentTask());
      if (st1 && st2) {
        const int64_t line = doc->cur_entry->y + 1;
        if (!StrCmpCpp(reinterpret_cast<const uint8_t *>(st1),
                       reinterpret_cast<const uint8_t *>(st2))) {
          Free(st1);
          st1 = BibleLine2VerseCpp(line, ',');
          const uint64_t args[]{reinterpret_cast<uintptr_t>(st1)};
          DocPrintCpp(sys_clip_doc, "$LK,\"BF:%s\"$", 1, args);
        } else {
          const uint64_t args[]{reinterpret_cast<uintptr_t>(st2),
                                uint64_t(line)};
          DocPrintCpp(sys_clip_doc, "$LK,\"FL:%s,%d\"$", 2, args);
        }
      }
      Free(st1);
      Free(st2);
    }
    return true;
  case 'L':
    if (desc)
      SetKeyDescription("Edit/Place Anchor, Put Link to Clip", handler);
    else {
      const uint64_t i = RandU32Cpp();
      ClipDelCpp();
      if (auto *doc = DocPut()) {
        const uint64_t args[]{reinterpret_cast<uintptr_t>(doc->filename.name),
                              i};
        DocPrintCpp(sys_clip_doc, "$LK,\"<TODO>\",A=\"FA:%s,ANC%d\"$", 2, args);
        auto *text =
            StrPrintJoin(nullptr, "$AN,\"<TODO>\",A=\"ANC%d\"$", 1, &i);
        PutS(text);
        Free(text);
      }
    }
    return true;
  case '1':
  case '2':
  case '3':
  case '4': {
    constexpr uint8_t chars[]{0xE3, 0xE9, 0xE8, 0xEA};
    const auto c = chars[ch - '1'];
    if (desc) {
      const char description[]{'D', 'o', 'l', ' ', '/', static_cast<char>(c),
                               0};
      SetKeyDescription(description, handler);
    } else
      PutKeyCpp(c, 0);
    return true;
  }
  case '9':
    put("Dol /Indent 5", "$ID,5$");
    return true;
  case '0':
    put("Dol /Unindent 5", "$ID,-5$");
    return true;
  }
  return false;
}

extern "C" bool MyPutSCpp(const char *)
{
  return false;
}

bool HomeKeyPlugIns()
{
  const CHomeExport exports[]{
      {"TimeIns", TimeInsHC}, {"MyPutKey", MyPutKeyHC}, {"MyPutS", MyPutSHC}};
  if (!HomeExports(exports, 3,
                   "extern U0 TimeIns();extern Bool MyPutKey(I64 ch,I64 "
                   "sc);extern Bool MyPutS(U8 *);"))
    return false;
  return KeyDevAddCpp(reinterpret_cast<uintptr_t>(MyPutKeyHC),
                      reinterpret_cast<uintptr_t>(MyPutSHC), 0x20000000, true);
}
