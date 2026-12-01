#include "../../Compiler/CompilerA.hpp"
#include "DolDoc.hpp"

extern "C" CQueVectU8 *EdRICodeCpp(CDoc *target);
extern "C" int64_t QueVectU8GetCpp(CQueVectU8 *v, int64_t idx);
extern "C" void QueVectU8DelCpp(CQueVectU8 *v);
extern "C" void SrvCmdLineHC();
extern "C" CJob *TaskExeCpp(CTask *srv, CTask *master, const char *src,
                            int64_t flags);
extern "C" uint64_t JobResScanCpp(CJob *job, int64_t *res);
extern "C" int64_t PopUpCpp(const char *src, CTask *parent, CTask **popup);
extern "C" int64_t GetMsgCpp(int64_t *arg1, int64_t *arg2, uint64_t mask,
                             CTask *task);
extern "C" char *DirFileCpp(const char *dirname, const char *name,
                            const char *extension);
extern "C" char *FileNameAbsCpp(const char *name, uint64_t flags);

static void EdReplaceTroubleOne(CDoc &doc, const char *original,
                                const char *safe, uint64_t num, bool to_safe)
{
  char buf[STR_LEN];
  StrPrintJoin(buf, safe, 1, &num);
  EdReplaceCpp(&doc, to_safe ? original : buf, to_safe ? buf : original, false,
               true, false);
}

static void EdReplaceTroubleAll(CDoc &doc, bool to_safe)
{
  EdReplaceTroubleOne(doc, "#assert", "//<@%d@>", 0, to_safe);
  EdReplaceTroubleOne(doc, "#define", "//<@%d@>", 1, to_safe);
  EdReplaceTroubleOne(doc, "#include", "//<@%d@>", 2, to_safe);
  EdReplaceTroubleOne(doc, "#if", "//<@%d@>", 3, to_safe);
  EdReplaceTroubleOne(doc, "#endif", "//<@%d@>", 4, to_safe);
  EdReplaceTroubleOne(doc, "#exe", "union @%d@", 5, to_safe);
  EdReplaceTroubleOne(doc, "'{'", "'<@%d@>'", 6, to_safe);
  EdReplaceTroubleOne(doc, "'}'", "'<@%d@>'", 7, to_safe);
}

static constexpr int64_t C_INDENT_SPACES = 2, ASM_RENUM_SPACING = 5;

enum : int64_t
{
  EF_REINDENT,
  EF_CMP_CHK,
  EF_RENUM_ASM,
  EF_CTRL_SLIDER,
  EF_CH_SC
};

static int64_t PopUpEdFmt()
{
  auto *doc = DocNewCpp(nullptr, nullptr);
  if (!doc)
    return DOCM_CANCEL;
  static constexpr char menu[] =
      "$LTBLUE$$MU,\"Compile Check\",LE=1$\n"
      "$MU,\"Reindent HolyC Fun (Beware braces in strings.)\",LE=0$\n"
      "$MU,\"Renum Asm Local @@ Labels for Fun\",LE=2$\n"
      "$MU,\"Insert Template Code: Ctrl Slider\",LE=3$\n"
      "$MU,\"Insert ASCII/Scan Code Hex Codes for key pressed\",LE=4$\n\n"
      "$MU,\"CANCEL\",LE=DOCM_CANCEL$\n\n"
      "$GREEN$<ALT-BACKSPACE>$FG$ to undo if not happy\n"
      "with the ress.\n";
  DocPutS(*doc, menu, sizeof(menu) - 1);
  const auto res = PopUpMenuCpp(doc, 0);
  DocDelCpp(doc);
  return res;
}

static void EdRemFunLeadingSpace(CDoc &doc)
{
  EdGoToFunCpp(&doc, false, false);
  auto *const start = doc.cur_entry;
  if (start == &doc.head)
    return;
  bool start_of_line = true;
  int64_t levels = 1;
  for (auto *entry = start->next; entry != &doc.head && levels;) {
    auto *next = entry->next;
    if (!(entry->de_flags & (DOCEG_DONT_EDIT & ~DOCEF_SCROLLING_X))) {
      switch (entry->Type()) {
      case DOCT_TEXT:
        if (entry->tag) {
          const char *ptr = entry->tag;
          if (start_of_line) {
            while (*ptr == ' ')
              ptr++;
            start_of_line = !*ptr;
            if (ptr != entry->tag) {
              auto *tag = StrNew(ptr, MemTaskHeap(doc.mem_task));
              if (tag) {
                Free(entry->tag);
                entry->tag = tag;
                ptr = tag;
              }
            }
          }
          if (!*ptr) {
            DocEntryDel(doc, *entry);
          } else {
            for (; *ptr && levels; ptr++) {
              levels += *ptr == '{';
              levels -= *ptr == '}';
            }
          }
        }
        break;
      case DOCT_TAB:
        if (start_of_line)
          DocEntryDel(doc, *entry);
        break;
      case DOCT_NEW_LINE:
        start_of_line = true;
        break;
      default:
        start_of_line = false;
      }
    }
    entry = next;
  }
  DocRecalc(doc);
  DocCenterCpp(&doc, RECALCt_NORMAL);
}

static void EdPutFunLeadingSpace(CDoc &doc, CQueVectU8 &indent)
{
  const auto end_y = indent.min_idx + indent.total_cnt;
  bool start_of_line = true;
  for (auto *entry = doc.cur_entry;
       entry != &doc.head && indent.min_idx <= entry->y && entry->y < end_y;
       entry = entry->next) {
    if (entry == doc.cur_entry ||
        (entry->de_flags & (DOCEG_DONT_EDIT & ~DOCEF_SCROLLING_X)))
      continue;
    if (entry->Type() == DOCT_NEW_LINE || entry->Type() == DOCT_SOFT_NEW_LINE) {
      start_of_line = true;
    } else if (start_of_line) {
      start_of_line = false;
      auto spaces = QueVectU8GetCpp(&indent, entry->y) * C_INDENT_SPACES;
      while (spaces > 0) {
        const auto type = spaces > 8 ? DOCT_TAB : DOCT_TEXT;
        auto *prefix =
            DocEntryNewBase(doc, type | doc.settings_head.dft_text_attr << 8);
        if (!prefix)
          break;
        if (type == DOCT_TEXT) {
          prefix->tag = reinterpret_cast<char *>(
              MAlloc(spaces + 1, MemTaskHeap(doc.mem_task)));
          if (!prefix->tag) {
            Free(prefix);
            break;
          }
          MemSet(prefix->tag, ' ', spaces);
          prefix->tag[spaces] = 0;
          prefix->max_col = spaces;
        }
        prefix->settings = entry->settings;
        DocEntryInsert(*prefix, *entry);
        spaces -= 8;
      }
    }
  }
}

struct CRenum
{
  CRenum *next, *last;
  char label[sizeof(CEdFindText::find_text)];
};

static int64_t EdRAGetU8(CDoc &doc)
{
  int64_t res = -1;
  while (doc.cur_entry != &doc.head && (doc.cur_entry->type & ATTRF_SEL) &&
         res < 0) {
    res = EdCurU8Cpp(&doc);
    auto *entry = doc.cur_entry;
    const auto col = doc.cur_col;
    EdCursorRight(doc, INT64_MIN);
    if (entry == doc.cur_entry && col == doc.cur_col)
      return -1;
  }
  return res;
}

static bool EdRACollect(CDoc &doc, CRenum &head)
{
  char buf[sizeof(CEdFindText::find_text)];
  buf[0] = buf[1] = '@';
  int64_t ch = EdRAGetU8(doc);
  while (ch >= 0) {
    if (ch != '@') {
      ch = EdRAGetU8(doc);
      continue;
    }
    ch = EdRAGetU8(doc);
    if (ch != '@')
      continue;
    ch = EdRAGetU8(doc);
    size_t i = 2;
    while (ch >= 0 && i < sizeof(buf) &&
           (char_bmp_alpha_numeric[ch / 32] & (1U << (ch % 32)))) {
      buf[i++] = char(ch);
      ch = EdRAGetU8(doc);
    }
    if (i < sizeof(buf)) {
      buf[i] = 0;
      while (ch >= 0 && (char_bmp_white_space[ch / 32] & (1U << (ch % 32))))
        ch = EdRAGetU8(doc);
      if (ch == ':') {
        ch = EdRAGetU8(doc);
        auto *label = reinterpret_cast<CRenum *>(
            MAlloc(sizeof(CRenum), CurrentTask()->data_heap));
        if (!label)
          return false;
        MemCpy(label->label, buf, i + 1);
        QueIns(*label, *head.last);
      }
    }
  }
  return true;
}

extern "C" void EdRenumAsmCpp(CDoc *doc)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  const bool unlocked = DocLock(*doc);
  CRenum head;
  QueInit(head.next, head.last);
  EdSelFunCpp(doc, true);
  const bool collected = EdRACollect(*doc, head);
  // Cursor movement splits text entries. Join them before searching again.
  DocRecalc(*doc);

  uint64_t num = 0;
  char buf[sizeof(CEdFindText::find_text)], buf2[sizeof(buf)];
  for (auto *label = head.next; label != &head;) {
    auto *next = label->next;
    if (collected) {
      num += ASM_RENUM_SPACING;
      StrPrintJoin(buf, "@#%02d", 1, &num);
      EdReplaceCpp(doc, label->label, buf, true, true, true);
    }
    Free(label);
    label = next;
  }
  for (; num; num -= ASM_RENUM_SPACING) {
    StrPrintJoin(buf, "@#%02d", 1, &num);
    StrPrintJoin(buf2, "@@%02d", 1, &num);
    EdReplaceCpp(doc, buf, buf2, true, true, true);
  }
  EdSelAllCpp(doc, false);
  DocRecalc(*doc);
  DocCenterCpp(doc, RECALCt_NORMAL);
  if (unlocked)
    DocUnlock(*doc);
}

static void EdCodeToolsBeep(CDoc &doc, bool beep)
{
  const bool unlocked = DocUnlock(doc);
  if (beep) {
    SndCpp(86);
    SleepCpp(150);
    SndCpp(0);
    SleepCpp(100);
    SndCpp(86);
    SleepCpp(150);
    SndCpp(0);
  }
  if (unlocked)
    DocLock(doc);
}

static bool EdCompileCheck(CDoc &doc)
{
  auto *parent = CurrentTask();
  auto *task = SpawnCpp(reinterpret_cast<uintptr_t>(SrvCmdLineHC), nullptr,
                        "Srv", -1, parent, 0, JOBF_ADD_TO_QUE);
  if (!task)
    return false;
  const auto run = [&](const char *src, int64_t &res) {
    auto *job = src ? TaskExeCpp(task, parent, src,
                                 JOBF_WAKE_MASTER | JOBF_FOCUS_MASTER)
                    : nullptr;
    return job && JobResScanCpp(job, &res);
  };
  const auto run_file = [&](const char *fmt, const char *file, int64_t &res) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(file), CCF_JUST_LOAD};
    auto *src = file ? MStrPrintCpp(fmt, 2, args) : nullptr;
    const bool okay = run(src, res);
    Free(src);
    return okay;
  };
  const auto find = [&](const char *name, const char *extension) {
    auto *candidate = DirFileCpp(doc.filename.name, name, extension);
    auto *file =
        candidate ? FileNameAbsCpp(candidate, FUF_Z_OR_NOT_Z) : nullptr;
    Free(candidate);
    if (file && !FileFindCpp(file, nullptr, 0)) {
      Free(file);
      file = nullptr;
    }
    return file;
  };

  WinHorzCpp(parent->win_left, parent->win_right, task);
  WinVertCpp(parent->win_top, parent->win_bottom, task);
  int64_t res;
  bool okay = false;
  auto *dir = DirCurCpp(parent, parent);
  if (run_file("Cd(\"%Q\");", dir, res)) {
    if (auto *project = find(nullptr, "PRJ.Z")) {
      auto *project_dir = DirFileCpp(project, nullptr, nullptr);
      if (run_file("Cd(\"%Q\");", project_dir, res)) {
        if (run_file("\"$WW,1$\";Cmp(\"%Q\",\"SysTmp\",\"SysTmp\");", project,
                     res) &&
            !res)
          okay = run("Load(\"SysTmp\",LDF_JUST_LOAD);", res);
        run("Del(\"SysTmp.*\");", res);
      }
      Free(project_dir);
      Free(project);
    } else {
      auto *load = find("Load", "HC.Z");
      okay = run_file("\"$WW,1$\";ExeFile(\"%Q\",%d);",
                      load ? load : doc.filename.name, res) &&
             res;
      Free(load);
    }
  }
  Free(dir);
  KillTask(task, false);
  return okay;
}

extern "C" void EdCodeTools2Cpp(CDoc *doc, int64_t tool_action, bool beep)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  const bool unlocked = DocLock(*doc);
  DocRecalc(*doc);
  int64_t goto_line_num = int64_t{doc->cur_entry->y} + 1;
  DocCaptureUndo(*doc, true);
  switch (tool_action) {
  case EF_CMP_CHK:
    if (doc->flags & DOCF_PLAIN_TEXT)
      DocFlagsToggle(*doc, DOCF_PLAIN_TEXT);
    if (!DocWriteCpp(doc, false) || !EdCompileCheck(*doc)) {
      PopUpOkCpp("Has Errors", nullptr);
      int64_t line = goto_line_num;
      char *filename;
      {
        CMemLock fix_lock(sys_semas[SEMA_FIX].flags);
        filename = ToFileLine(dbg.fix_file_line, line);
      }
      if (filename && !StrNCmpCpp(filename, doc->filename.name, STR_LEN))
        goto_line_num = line;
      Free(filename);
    }
    break;
  case EF_REINDENT: {
    EdReplaceTroubleAll(*doc, true);
    DocGoToLineCpp(doc, goto_line_num);
    if (EdGoToFunCpp(doc, false, false)) {
      if (auto *indent = EdRICodeCpp(doc)) {
        EdCodeToolsBeep(*doc, beep);
        EdRemFunLeadingSpace(*doc);
        DocGoToLineCpp(doc, indent->min_idx + 1);
        EdPutFunLeadingSpace(*doc, *indent);
        QueVectU8DelCpp(indent);
      }
    }
    EdReplaceTroubleAll(*doc, false);
    break;
  }
  case EF_RENUM_ASM:
    if (EdGoToFunCpp(doc, false, true)) {
      if (EdCurU8Cpp(doc) == ':') {
        EdCursorRight(*doc, INT64_MIN);
        if (EdCurU8Cpp(doc) == ':')
          EdCursorRight(*doc, INT64_MIN);
      } else if (EdCurU8Cpp(doc) == '{') {
        EdCursorRight(*doc, INT64_MIN);
      }
      DocRecalc(*doc);
      EdCodeToolsBeep(*doc, beep);
      EdRenumAsmCpp(doc);
    }
    break;
  }
  DocRecalc(*doc);
  DocGoToLineCpp(doc, goto_line_num);
  if (unlocked)
    DocUnlock(*doc);
}

extern "C" void EdPopUpChSCCpp(int64_t *ch, int64_t *scan)
{
  if (!ch || !scan)
    return;
  auto *doc = DocPut();
  if (!doc)
    return;
  constexpr char message[] = "Press A Key\n";
  DocPutS(*doc, message, sizeof(message) - 1);
  doc->flags |= DOCF_SIZE_MIN;
  int64_t sc;
  do {
    GetMsgCpp(ch, &sc, 1 << MSG_KEY_DOWN, nullptr);
  } while (uint8_t(sc) == SC_SHIFT || uint8_t(sc) == SC_CTRL ||
           uint8_t(sc) == SC_ALT);
  *scan = sc;
}

static void EdChSC(CDoc &doc)
{
  int64_t ch = 0, sc = INT64_MIN;
  const uint64_t ptrs[]{reinterpret_cast<uintptr_t>(&ch),
                        reinterpret_cast<uintptr_t>(&sc)};
  char src[STR_LEN];
  StrPrintJoin(src, "EdPopUpChSC(%d,%d);", 2, ptrs);
  PopUpCpp(src, CurrentTask(), nullptr);
  if (sc == INT64_MIN)
    return;
  const char *fmt = nullptr;
  switch (ch) {
  case CH_BACKSPACE:
    fmt = "CH_BACKSPACE,0x%X";
    break;
  case '\n':
    fmt = "'\\n',0x%X";
    break;
  case '$':
    fmt = "'$$',0x%X";
    break;
  case '\\':
    fmt = "'\\\\',0x%X";
    break;
  case '\'':
    fmt = "'\\'',0x%X";
    break;
  case CH_ESC:
    fmt = "CH_ESC,0x%X";
    break;
  case CH_SHIFT_ESC:
    fmt = "CH_SHIFT_ESC,0x%X";
    break;
  case ' ':
    fmt = "CH_SPACE,0x%X";
    break;
  case CH_SHIFT_SPACE:
    fmt = "CH_SHIFT_SPACE,0x%X";
    break;
  }
  if (fmt) {
    const uint64_t arg = sc;
    DocPrintCpp(&doc, fmt, 1, &arg);
  } else {
    uint64_t args[]{uint64_t(ch), uint64_t(sc)};
    if (1 <= ch && ch <= 26) {
      args[0] += '@';
      fmt = "CH_CTRL%C,0x%X";
    } else if (0 <= ch && ch <= UINT8_MAX &&
               (char_bmp_displayable[ch / 32] & (1U << (ch % 32)))) {
      fmt = "'%c',0x%X";
    } else {
      fmt = "0x%X,0x%X";
    }
    DocPrintCpp(&doc, fmt, 2, args);
  }
}

extern "C" void EdCodeToolsCpp(CDoc *doc)
{
  if (!doc || doc->doc_signature != DOC_SIGNATURE_VAL)
    return;
  const auto tool_action = PopUpEdFmt();
  switch (tool_action) {
  case EF_CMP_CHK:
  case EF_REINDENT:
  case EF_RENUM_ASM:
    EdCodeTools2Cpp(doc, tool_action, true);
    break;
  case EF_CTRL_SLIDER:
    TemplateCtrlSliderCpp(doc);
    break;
  case EF_CH_SC:
    EdChSC(*doc);
    break;
  }
}
