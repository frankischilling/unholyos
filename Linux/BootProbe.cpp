#include "BootProbe.hpp"
#include "../Kernel/KernelB.hpp"
#include "../Kernel/KExts.hpp"
#include "../Adam/Gr/GrGlbls.hpp"
#include "../Adam/DolDoc/DolDoc.hpp"
#include "../Compiler/CompilerA.hpp"

static uint64_t BootFileHash(uint64_t hash, const uint8_t *buf, size_t bytes)
{
  for (size_t i = 0; i < bytes; i++)
    hash = (hash ^ buf[i]) * 1099511628211ULL;
  return hash;
}

static void BootDVDReport(const CDrv &dv)
{
  CRedSeaDirEntry boot, kernel;
  if (!RedSeaFileFind(dv, dv.root_clus, "0000Boot", true, boot) ||
      !RedSeaFileFind(dv, boot.clus, "0000Kernel.BIN.C", false, kernel)) {
    SerialPutS("UnholyOS: Kernel file not found on boot DVD\r\n");
    return;
  }

  uint8_t buf[4 * DVD_BLK_SIZE];
  uint64_t hash = 14695981039346656037ULL;
  for (uint64_t pos = 0; pos < kernel.size;) {
    uint64_t left = kernel.size - pos;
    size_t bytes = left < sizeof(buf) ? left : sizeof(buf);
    if (!RedSeaFileRead(dv, kernel, pos, buf, bytes)) {
      SerialPutS("UnholyOS: Could not read the kernel file from boot DVD\r\n");
      return;
    }
    hash = BootFileHash(hash, buf, bytes);
    pos += bytes;
  }

  SerialPutS("UnholyOS: RedSea drive ");
  SerialPutHex(reinterpret_cast<uintptr_t>(&dv));
  SerialPutS(", port ");
  SerialPutHex(dv.bd->base0);
  SerialPutS(", unit ");
  SerialPutHex(dv.bd->unit);
  SerialPutS(", root ");
  SerialPutHex(dv.root_clus);
  SerialPutS(", kernel cluster ");
  SerialPutHex(kernel.clus);
  SerialPutS(", size ");
  SerialPutHex(kernel.size);
  SerialPutS(", hash ");
  SerialPutHex(hash);
  SerialPutS("\r\n");
}

void BootCompilerImageReport(const CLoadedModule &module)
{
  auto *entry = reinterpret_cast<CHashGeneric *>(
      HashFind("/Compiler/Compiler", adam_task->hash_table, HTT_MODULE));
  if (!entry || !entry->user_data0)
    return;
  auto *image = reinterpret_cast<const uint8_t *>(entry->user_data0);
  CBinFile header;
  MemCpy(&header, image, sizeof(header));
  SerialPutS("UnholyOS: compiler module ");
  SerialPutHex(reinterpret_cast<uintptr_t>(&module));
  SerialPutS(", image ");
  SerialPutHex(entry->user_data0);
  SerialPutS(", size ");
  SerialPutHex(header.file_size);
  SerialPutS(", patch table ");
  SerialPutHex(header.patch_table_offset);
  SerialPutS(", loaded hash ");
  SerialPutHex(BootFileHash(14695981039346656037ULL, image, header.file_size));
  SerialPutS("\r\n");
}

void BootOpcodeResourceReport(const CDrv &dvd)
{
  CRedSeaDirEntry probe;
  if (!RedSeaFileFind(dvd, dvd.root_clus, "OpcodeProbe.HC", false, probe))
    return;
  uint8_t letter = 'Z';
  while (letter >= 'A' && (letter == blkdev.boot_drv_let ||
                           letter == dvd.drv_let || MountedDrive(letter)))
    --letter;
  if (letter < 'A')
    return;

  auto &task = *CurrentTask();
  auto *heap = adam_task->data_heap;
  // RedSeaISO also uses a temporary drive without registering a drive letter.
  CBlkDev bd{};
  CDrv ram{};
  bd.type = BDT_RAM;
  bd.RAM_dsk = CAlloc(8 * BLK_SIZE, heap);
  bd.max_blk = 7;
  ram.bd = &bd;
  ram.drv_let = letter;
  ram.size = 8;
  if (!bd.RAM_dsk || !RedSeaFormatRAM(ram, 1) || !RedSeaMkDir(ram, "/Home")) {
    Free(bd.RAM_dsk);
    return;
  }

  auto *drive = task.cur_dv;
  auto *dir = task.cur_dir;
  const auto boot = blkdev.boot_drv_let;
  char cwd[] = "/Home";
  task.cur_dv = &ram;
  task.cur_dir = cwd;
  blkdev.boot_drv_let = letter;
  const auto used = heap->used_u8s;
  bool missing = !AsmHashLoad();
  missing = missing && !AsmHashFind("MOV", HTT_OPCODE) &&
            !AsmHashFind("XMM7", HTT_REG) &&
            !AsmHashFind("noargpop", HTT_KEYWORD) &&
            !AsmHashFind("BINFILE", HTT_ASM_KEYWORD) && heap->used_u8s == used;

  blkdev.boot_drv_let = boot;
  bool loaded = AsmHashLoad();
  auto *opcode = AsmHashFind("MOV_RAX_CR4", HTT_OPCODE);
  auto *reg = AsmHashFind("XMM7", HTT_REG);
  auto *keyword = AsmHashFind("noargpop", HTT_KEYWORD);
  auto *directive = AsmHashFind("BINFILE", HTT_ASM_KEYWORD);
  loaded = loaded && opcode && reg && keyword && directive &&
           task.cur_dv == &ram && task.cur_dir == cwd;
  const auto cached_used = heap->used_u8s;
  blkdev.boot_drv_let = letter;
  bool cached = AsmHashLoad();
  cached = cached && AsmHashFind("MOV_RAX_CR4", HTT_OPCODE) == opcode &&
           AsmHashFind("XMM7", HTT_REG) == reg &&
           AsmHashFind("noargpop", HTT_KEYWORD) == keyword &&
           AsmHashFind("BINFILE", HTT_ASM_KEYWORD) == directive &&
           heap->used_u8s == cached_used && task.cur_dv == &ram &&
           task.cur_dir == cwd;
  blkdev.boot_drv_let = boot;
  task.cur_dv = drive;
  task.cur_dir = dir;
  Free(bd.RAM_dsk);
  SerialPutS("UnholyOS: opcode resource checks ");
  SerialPutHex(uint64_t(missing) | (uint64_t(loaded) << 1) |
               (uint64_t(cached) << 2));
  SerialPutS("\r\n");
}

static void BootStartupReport(const CDrv &dv)
{
  size_t size;
  auto *src = FileRead(dv, "/StartOS.HC", size, adam_task->data_heap);
  if (!src)
    return;
  SerialPutS("UnholyOS: StartOS.HC size ");
  SerialPutHex(size);
  SerialPutS(", hash ");
  SerialPutHex(BootFileHash(14695981039346656037ULL, src, size));
  SerialPutS("\r\n");
  Free(src);
}

static uint64_t BootLexHash(const char *src, int64_t flags,
                            CHashTable *table = nullptr,
                            const char *filename = nullptr, CDoc *doc = nullptr)
{
  CCmpCtrl cc;
  CLexFile file;
  LexSourceInit(cc, file, src, flags, filename, table);
  if (doc && !LexAttachDoc(cc, *doc, &file))
    return 0;
  uint64_t hash = 14695981039346656037ULL;
  int64_t token;
  do {
    token = table ? Lex(cc) : LexRaw(cc);
    if (token == TK_ERROR) {
      hash = 0;
      break;
    }
    auto *current = cc.lex_include_stk;
    const int64_t position[]{token, cc.last_line_num, current->line_num,
                             cc.last_U16};
    hash = BootFileHash(hash, reinterpret_cast<const uint8_t *>(position),
                        sizeof(position));
    if (table || doc) {
      const int64_t level[]{current->depth, current->flags};
      hash = BootFileHash(hash, reinterpret_cast<const uint8_t *>(level),
                          sizeof(level));
    }
    if (token == TK_INS_BIN) {
      hash = BootFileHash(hash, reinterpret_cast<const uint8_t *>(&cc.cur_str_len),
                          sizeof(cc.cur_str_len));
      if (cc.cur_str)
        hash = BootFileHash(hash, reinterpret_cast<const uint8_t *>(cc.cur_str),
                            cc.cur_str_len);
    } else if (token == TK_IDENT || token == TK_STR)
      hash = BootFileHash(hash, reinterpret_cast<const uint8_t *>(cc.cur_str),
                          cc.cur_str_len);
    else if (token == TK_I64 || token == TK_CHAR_CONST || token == TK_INS_BIN_SIZE)
      hash = BootFileHash(hash, reinterpret_cast<const uint8_t *>(&cc.cur_i64),
                          sizeof(cc.cur_i64));
    else if (token == TK_F64)
      hash = BootFileHash(hash, reinterpret_cast<const uint8_t *>(&cc.cur_f64),
                          sizeof(cc.cur_f64));
  } while (token != TK_EOF);
  LexSourceDel(cc);
  return hash;
}

static void BootLexReport(const CDrv &dv)
{
  size_t size;
  auto *src = FileRead(dv, "/LexProbe.HC", size, adam_task->data_heap);
  if (!src)
    return;
  constexpr char flags_source[] = "@A .7 '..' #\\\n// Comment\r\nP\x1F"
                                  "Q\x05" "9 \x80" "_\n/* Unterminated";
  SerialPutS("UnholyOS: source lexer ");
  SerialPutHex(BootLexHash(reinterpret_cast<const char *>(src), 0));
  SerialPutS(", lexer flags ");
  SerialPutHex(BootLexHash(flags_source,
                          CCF_KEEP_NEW_LINES | CCF_KEEP_DOT | CCF_KEEP_AT_SIGN |
                              CCF_NO_CHAR_CONST));
  SerialPutS("\r\n");
  Free(src);
}

static void BootDirectiveReport(const CDrv &dv)
{
  size_t size;
  auto *heap = adam_task->data_heap;
  auto *src = FileRead(dv, "/LexDirectives.HC", size, heap);
  if (!src)
    return;
  if (!AsmHashLoad()) {
    Free(src);
    return;
  }
  auto *name = FileNameAbs("/LexDirectives.HC", *adam_task);
  auto *nested = FileNameAbs("/LexNested.HH", *adam_task);
  auto *guide = FileNameAbs("LexGuide.DD.Z", *adam_task);
  uint64_t nested_arg = reinterpret_cast<uintptr_t>(nested);
  auto *link = nested ? MStrPrintCpp("FL:%s,1", 1, &nested_arg) : nullptr;
  SerialPutS("UnholyOS: source directives");
  const auto used = heap->used_u8s;
  constexpr int64_t modes[]{0, CCF_AOT_COMPILE};
  bool symbols = name && guide && link;
  for (int64_t flags : modes) {
    uint64_t value = 0;
    if (auto *keywords = CmpAsmHashNew()) {
      auto *table = HashTableNew(128, heap);
      if (table) {
        table->next = keywords;
        value = BootLexHash(reinterpret_cast<const char *>(src), flags, table,
                            name);
        auto *base = reinterpret_cast<CHashDefineStr *>(
            HashFind("LEX_BASE", table, HTT_DEFINE_STR));
        auto *prior = reinterpret_cast<CHashDefineStr *>(
            HashFind("LEX_BASE", table, HTT_DEFINE_STR, 2));
        auto *inner = reinterpret_cast<CHashDefineStr *>(
            HashFind("LEX_INNER", table, HTT_DEFINE_STR));
        auto *help = guide ? reinterpret_cast<CHashSrcSym *>(
                                HashFind(guide, table, HTT_HELP_FILE))
                           : nullptr;
        auto eq = [](const char *s, const char *expected) {
          return s && expected &&
                 !StrCmpCpp(reinterpret_cast<const uint8_t *>(s),
                            reinterpret_cast<const uint8_t *>(expected));
        };
        symbols = symbols && base && eq(base->data, "21") &&
                  base->cnt == -1 && prior && eq(prior->data, "40") &&
                  inner && eq(inner->sym.src_link, link) &&
                  !HashFind("LEX_BAD", table, HTT_DEFINE_STR) && help &&
                  (help->hash.type & HTF_PUBLIC) && eq(help->idx, "Lexer/Probe");
        CCmpCtrl cc;
        CLexFile file;
        LexSourceInit(cc, file, "BEFORE LEX_BASE", flags, name, table);
        symbols = symbols && Lex(cc) == TK_IDENT;
        const char *text = cc.cur_str;
        symbols = symbols && Lex(cc) == TK_I64 && cc.cur_i64 == 21 &&
                  cc.cur_str == text;
        LexSourceDel(cc);
        HashTableDelCpp(table);
      }
      HashTableDelCpp(keywords);
    }
    symbols = symbols && value;
    SerialPutS(" ");
    SerialPutHex(value);
  }
  SerialPutS(", heap ");
  SerialPutHex(heap->used_u8s == used);
  SerialPutS(", symbols ");
  SerialPutHex(symbols);
  SerialPutS("\r\n");
  Free(link);
  Free(guide);
  Free(nested);
  Free(name);
  Free(src);
}

static void BootDocLexReport(const CDrv &dv)
{
  CRedSeaDirEntry entry;
  if (!RedSeaFileFind(dv, dv.root_clus, "TextDemo.HC", false, entry))
    return;
  const auto used = adam_task->data_heap->used_u8s;
  uint64_t doc_hash = 0, text_hash = 0, sprite_hash = 0;
  constexpr char doc_text[] =
      "\n$FG,4$\tAL$SY,-3$pha$SY,0$Tag\tBe$SY,2$ta;\n"
      "$AN,\"Marker\"$Alpha\t\"A$FG,12$B$FG$ C$$D\";\n";
  if (auto *doc = DocNewCpp(nullptr, adam_task)) {
    doc->flags |= DOCF_DBL_DOLLARS;
    DocLoadCpp(doc, reinterpret_cast<const uint8_t *>(doc_text),
               sizeof(doc_text) - 1);
    doc_hash = BootLexHash(nullptr, CCF_KEEP_NEW_LINES, nullptr, nullptr, doc);
    DocDelCpp(doc);
  }
  if (auto *table = CmpAsmHashNew()) {
    auto run_level = SYS_RUN_LEVEL;
    SYS_RUN_LEVEL |= RLF_DOC;
    text_hash = BootLexHash("#include \"/TextDemo.HC\"\n", 0, table);
    sprite_hash = BootLexHash("#define GR_WIDTH 640\n#define GR_HEIGHT 480\n"
                              "#include \"/SpritePlot.HC\"\n",
                              0, table);
    SYS_RUN_LEVEL = run_level;
    HashTableDelCpp(table);
  }
  SerialPutS("UnholyOS: DolDoc source ");
  SerialPutHex(doc_hash);
  SerialPutS(", text ");
  SerialPutHex(text_hash);
  SerialPutS(", sprite ");
  SerialPutHex(sprite_hash);
  SerialPutS(", heap ");
  SerialPutHex(used == adam_task->data_heap->used_u8s);
  SerialPutS("\r\n");
}

static void BootExpressionReport(const CDrv &dv)
{
  auto *heap = adam_task->data_heap;
  size_t size;
  auto *src = FileRead(dv, "/ExpressionProbe.HC", size, heap);
  if (!src)
    return;
  const auto data_used = heap->used_u8s;
  const auto code_used = adam_task->code_heap->used_u8s;
  uint64_t hash = 0;
  uint64_t count = 0;
  bool rejected = false;
  if (auto *table = CmpAsmHashNew()) {
    constexpr const char *names[]{"expr_i", "expr_u", "expr_f", "expr_divisor"};
    constexpr const char *types[]{"I64i", "U64i", "F64", "I64i"};
    constexpr uint64_t signed_initial = static_cast<uint64_t>(-17);
    uint64_t values[]{signed_initial, 0x8000000000000003, 0x3ff4000000000000, 1};
    CHashGlblVar vars[4];
    MemSet(vars, 0, sizeof(vars));
    for (unsigned i = 0; i < 4; ++i) {
      vars[i].sym.hash.str = names[i];
      vars[i].sym.hash.type = HTT_GLBL_VAR;
      vars[i].var_class = reinterpret_cast<CHashClass *>(
          HashFind(types[i], table, HTT_INTERNAL_TYPE));
      vars[i].size = sizeof(values[i]);
      vars[i].data_addr = reinterpret_cast<uint8_t *>(&values[i]);
      HashAdd(&vars[i].sym.hash, table);
    }
    CCmpCtrl cc;
    CLexFile file;
    LexSourceInit(cc, file, reinterpret_cast<const char *>(src), 0,
                  "/ExpressionProbe.HC", table);
    hash = 14695981039346656037ULL;
    while (Lex(cc) != TK_EOF) {
      CRawType type;
      auto *machine = LexExpression2Bin(cc, type);
      if (!machine || cc.token != ';') {
        Free(machine);
        hash = 0;
        break;
      }
      uint64_t first = CallHolyC0(machine);
      values[0] = 28;
      uint64_t second = CallHolyC0(machine);
      values[0] = signed_initial;
      Free(machine);
      uint64_t entry[]{type, first, second};
      hash = BootFileHash(hash, reinterpret_cast<const uint8_t *>(entry),
                          sizeof(entry));
      ++count;
    }
    LexSourceDel(cc);
    LexSourceInit(cc, file, "1 + ;", 0, "/ExpressionProbe.HC", table);
    Lex(cc);
    CRawType type;
    auto *invalid = LexExpression2Bin(cc, type);
    rejected = !invalid;
    Free(invalid);
    LexSourceDel(cc);
    for (auto &var : vars)
      HashRemove(&var.sym.hash, table);
    HashTableDelCpp(table);
  }
  SerialPutS("UnholyOS: native expressions ");
  SerialPutHex(count);
  SerialPutS(", hash ");
  SerialPutHex(hash);
  SerialPutS(", heap ");
  SerialPutHex(heap->used_u8s == data_used &&
               adam_task->code_heap->used_u8s == code_used);
  SerialPutS(", rejected ");
  SerialPutHex(rejected);
  SerialPutS("\r\n");
  Free(src);
}

static void BootCompilerTableDel(CHashTable *table)
{
  for (int64_t i = 0; i <= table->mask; ++i)
    for (auto *entry = table->body[i]; entry; entry = entry->next)
      if (entry->type & HTT_FUN) {
        auto *fun = reinterpret_cast<CHashFun *>(entry);
        if (!(fun->cls.flags & FF__EXTERN)) {
          Free(fun->exe_addr);
          for (auto *member = fun->cls.member_lst_and_root; member;
               member = member->next)
            if (member->flags & MLF_STATIC)
              Free(member->static_data);
        }
      }
  HashTableDelCpp(table);
}

static void BootFunctionReport(const CDrv &dv)
{
  auto *heap = adam_task->data_heap;
  size_t size;
  auto *src = FileRead(dv, "/FunctionProbe.HC", size, heap);
  if (!src)
    return;
  const auto data_used = heap->used_u8s;
  const auto code_used = adam_task->code_heap->used_u8s;
  uint64_t hash = 0, count = 0;
  bool command = false, abi = false, rejected = false;
  if (auto *table = CmpAsmHashNew()) {
    auto *last_fun = adam_task->last_fun;
    auto answer = adam_task->answer;
    auto answer_type = adam_task->answer_type;
    auto new_answer = adam_task->new_answer;
    CCmpCtrl cc;
    CLexFile file;
    LexSourceInit(cc, file, reinterpret_cast<const char *>(src), 0,
                  "/FunctionProbe.HC", table);
    hash = 14695981039346656037ULL;
    for (Lex(cc); cc.token != TK_EOF;) {
      uint8_t *machine;
      CRawType type;
      if (!LexStmt2Bin(cc, machine, type)) {
        hash = 0;
        break;
      }
      if (machine) {
        uint64_t entry[]{type, CallHolyC0(machine)};
        hash = BootFileHash(hash, reinterpret_cast<const uint8_t *>(entry),
                            sizeof(entry));
        Free(machine);
        ++count;
      }
    }
    LexSourceDel(cc);
    uint64_t result;
    LexSourceInit(cc, file,
                  "CallPack(2); if (CallSeries(3)==22) call_result=42; "
                  "call_result;",
                  0, nullptr, table);
    Lex(cc);
    command = ExeCmdLine(cc, result) && result == 42 &&
              adam_task->answer == 42 && adam_task->answer_type == RT_I64;
    LexSourceDel(cc);
    auto *target = reinterpret_cast<CHashFun *>(
        HashFind("CallPack", table, HTT_FUN));
    auto *shift = reinterpret_cast<CHashFun *>(
        HashFind("CallShift", table, HTT_FUN));
    auto *diff = reinterpret_cast<CHashFun *>(
        HashFind("CallDifference", table, HTT_FUN));
    auto *sum = reinterpret_cast<CHashFun *>(HashFind("CallSum", table, HTT_FUN));
    abi = target && (target->cls.sym.hash.type & HTF_PUBLIC) &&
          FunPopsArgs(*target) && shift && FunPopsArgs(*shift) &&
          diff && !FunPopsArgs(*diff) && sum && FunPopsArgs(*sum) &&
          CallHolyC2(reinterpret_cast<uintptr_t>(sum->exe_addr), 19, 23) == 42;

    LexSourceInit(cc, file, "I64 Invalid(I64 x) { return x + ; }",
                  0, nullptr, table);
    Lex(cc);
    rejected = !ExeCmdLine(cc, result) &&
               !HashFind("Invalid", table, HTT_FUN);
    LexSourceDel(cc);
    LexSourceInit(cc, file, "I64 Invalid(I64 x, y) { return x; }",
                  0, nullptr, table);
    Lex(cc);
    rejected = rejected && !ExeCmdLine(cc, result) &&
               !HashFind("Invalid", table, HTT_FUN);
    LexSourceDel(cc);
    LexSourceInit(cc, file,
                  "I64 Invalid(I64 x) { I64 a=0; if (x) { break; } return a; }",
                  0, nullptr, table);
    Lex(cc);
    rejected = rejected && !ExeCmdLine(cc, result) &&
               !HashFind("Invalid", table, HTT_FUN);
    LexSourceDel(cc);
    adam_task->last_fun = last_fun;
    adam_task->answer = answer;
    adam_task->answer_type = answer_type;
    adam_task->new_answer = new_answer;
    BootCompilerTableDel(table);
  }
  SerialPutS("UnholyOS: native functions ");
  SerialPutHex(count);
  SerialPutS(", hash ");
  SerialPutHex(hash);
  SerialPutS(", checks ");
  SerialPutHex(command | (abi << 1) | (rejected << 2) |
               ((heap->used_u8s == data_used &&
                 adam_task->code_heap->used_u8s == code_used) << 3));
  SerialPutS("\r\n");
  Free(src);
}

static void BootPrintReport(const CDrv &dv, const char *path)
{
  auto *heap = adam_task->data_heap;
  size_t size;
  auto *src = FileRead(dv, path, size, heap);
  if (!src)
    return;
  const auto data_used = heap->used_u8s;
  const auto code_used = adam_task->code_heap->used_u8s;
  auto *old_fun = adam_task->last_fun;
  bool compiled = false;
  SerialPutS("UnholyOS: executing ");
  SerialPutS(path);
  SerialPutS("\r\n");
  if (auto *table = CmpAsmHashNew()) {
    CCmpCtrl cc;
    CLexFile file;
    LexSourceInit(cc, file, reinterpret_cast<const char *>(src), 0, path,
                  table);
    compiled = true;
    Lex(cc);
    while (cc.token != TK_EOF) {
      uint8_t *machine;
      CRawType type;
      if (!LexStmt2Bin(cc, machine, type)) {
        compiled = false;
        break;
      }
      if (machine) {
        CallHolyC0(machine);
        // These fixtures send their strings to output during the call.
        Free(machine);
      }
    }
    LexSourceDel(cc);
    adam_task->last_fun = old_fun;
    BootCompilerTableDel(table);
  }
  SerialPutS("UnholyOS: finished ");
  SerialPutS(path);
  SerialPutS(", checks ");
  SerialPutHex(compiled | ((heap->used_u8s == data_used &&
                            adam_task->code_heap->used_u8s == code_used) << 1));
  SerialPutS("\r\n");
  Free(src);
}

static CExeResult BootFileProgramReport(const CDrv &dv, const char *path)
{
  CRedSeaDirEntry entry;
  size_t prefix;
  if (!RedSeaFileLookup(dv,path,false,false,entry,prefix))
    return {};
  SerialPutS("UnholyOS: executing ");
  SerialPutS(path);
  SerialPutS("\r\n");
  auto run = ExeFile(path);
  SerialPutS("UnholyOS: finished ");
  SerialPutS(path);
  SerialPutS(", checks ");
  SerialPutHex(run.okay);
  SerialPutS("\r\n");
  return run;
}

static void BootTimeClockReport(const CDrv &dvd)
{
  CRedSeaDirEntry entry;
  size_t prefix;
  if (!MountedDrive('B') ||
      !RedSeaFileLookup(dvd,"/TimeClockProbe.HC",false,false,entry,prefix))
    return;
  auto *task=CurrentTask();
  auto *saved_dir=DirCurCpp(task,task);
  auto *home=StrNew("B:/",task->data_heap);
  if (saved_dir && home) {
    auto *saved_home=blkdev.home_dir;
    blkdev.home_dir=home;
    BootFileProgramReport(dvd,"/TimeClockProbe.HC");
    blkdev.home_dir=saved_home;
    CdCpp(saved_dir,false);
  }
  Free(home);
  Free(saved_dir);
}

static void BootGuestFileReport(const CDrv &ram, const char *path)
{
  CRedSeaDirEntry entry;
  size_t prefix;
  if (!RedSeaFileLookup(ram, path, false, false, entry, prefix))
    return;
  SerialPutS("UnholyOS: guest file ");
  SerialPutS(path);
  SerialPutS(", address ");
  SerialPutHex(reinterpret_cast<uintptr_t>(ram.bd->RAM_dsk) +
               entry.clus * BLK_SIZE);
  SerialPutS(", size ");
  SerialPutHex(entry.size);
  SerialPutS("\r\n");
}

static void BootRasterReport(const CDrv &dv)
{
  if (!BootFileProgramReport(dv, "/RasterProbe.HC").okay)
    return;
  if (auto *ram = MountedDrive('B'))
    BootGuestFileReport(*ram, "/RasterProbe.GR.Z");
  BootFileProgramReport(dv, "/Blot3Probe.HC");
  BootFileProgramReport(dv, "/DepthSpansProbe.HC");
  BootFileProgramReport(dv, "/MatrixProbe.HC");
  BootFileProgramReport(dv, "/PenProbe.HC");
  BootFileProgramReport(dv, "/ArrowProbe.HC");
  BootFileProgramReport(dv, "/TaskSettingsProbe.HC");
  BootFileProgramReport(dv, "/WinScrollProbe.HC");
  BootFileProgramReport(dv, "/ScrollControlsProbe.HC");
  BootFileProgramReport(dv, "/DocRefreshProbe.HC");
  BootFileProgramReport(dv, "/ViewAnglesProbe.HC");
  BootFileProgramReport(dv, "/MenuProbe.HC");
  SerialPutS("UnholyOS: raster context ");
  SerialPutHex(reinterpret_cast<uintptr_t>(gr.dc->body));
  SerialPutS("\r\n");
  BootFileProgramReport(dv, "/Lines.HC");
}

static void BootGridReport(const CDrv &dv)
{
  auto draw = gr.fp_draw_ms;
  auto grid = ms_grid;
  if (!BootFileProgramReport(dv, "/Grid.HC").okay || gr.fp_draw_ms != draw)
    return;
  auto *before = reinterpret_cast<const uint8_t *>(&grid);
  auto *after = reinterpret_cast<const uint8_t *>(&ms_grid);
  for (size_t i = 0; i < sizeof(grid); ++i)
    if (before[i] != after[i])
      return;
  SerialPutS("UnholyOS: Grid restored the cursor and mouse grid\r\n");
}

static void BootVariadicReport(const CDrv &dvd, CTask &task, const char *source,
                               const char *path, const char *compile)
{
  if (!BootFileProgramReport(dvd, source).okay)
    return;
  auto *ram = MountedDrive('B');
  if (!ram)
    return;
  auto compiled = ExePutS(compile, nullptr, 0);
  if (!compiled.okay || compiled.value)
    return;
  SerialPutS("UnholyOS: executing ");
  SerialPutS(path);
  SerialPutS("\r\n");
  auto *mod = Load(*ram, path, task, LDF_JUST_LOAD);
  bool okay = mod && LoadPass2(*mod);
  SerialPutS("UnholyOS: finished ");
  SerialPutS(path);
  SerialPutS(", checks ");
  SerialPutHex(okay);
  SerialPutS("\r\n");
  if (okay)
    BootGuestFileReport(*ram, path);
}

static void BootFunctionPtrReport(const CDrv &dvd, CTask &task)
{
  BootVariadicReport(
      dvd, task, "/FunctionPtrProbe.HC", "/FunctionPtrProbe.BIN.Z",
      "Cmp(\"::/FunctionPtrProbe.HC\",,\"B:/FunctionPtrProbe.BIN.Z\");");
}

static void BootTryReport(const CDrv &dvd, CTask &task)
{
  if (!BootFileProgramReport(dvd, "/TryProbe.HC").okay)
    return;
  auto invalid = ExePutS("try { 1; }", nullptr, 0);
  if (!invalid.okay && !invalid.exception)
    SerialPutS("UnholyOS: try rejected missing catch\r\n");
  auto *ram = MountedDrive('B');
  if (!ram)
    return;
  auto compiled =
      ExePutS("Cmp(\"::/TryProbe.HC\",,\"B:/TryProbe.BIN.Z\");", nullptr, 0);
  if (!compiled.okay || compiled.value)
    return;
  constexpr const char *path = "/TryProbe.BIN.Z";
  SerialPutS("UnholyOS: executing /TryProbe.BIN.Z\r\n");
  auto *mod = Load(*ram, path, task, LDF_JUST_LOAD);
  if (!mod || !LoadPass2(*mod))
    return;
  SerialPutS("UnholyOS: finished /TryProbe.BIN.Z, checks "
             "0x0000000000000001\r\n");
  BootGuestFileReport(*ram, path);
}

extern "C" CBlkDev *BlkDevNextFreeSlotCpp(uint8_t letter, int64_t type);
extern "C" int64_t BlkDevAddCpp(CBlkDev *bd, int64_t prt_num, uint8_t whole,
                               uint8_t make_free);

static void BootStagedLoadReport(const CDrv &dvd, const char *probe,
                                 const char *consumer, const char *ram_consumer,
                                 const char *marker)
{
  CRedSeaDirEntry entry;
  size_t prefix;
  if (!RedSeaFileLookup(dvd, probe, false, false, entry, prefix) ||
      MountedDrive('B'))
    return;
  auto *bd = BlkDevNextFreeSlotCpp('B', BDT_RAM);
  bd->max_blk = 2047;
  if (BlkDevAddCpp(bd, INT64_MIN, false, true) != 1)
    return;
  auto *ram = MountedDrive('B');
  if (!ram || ram->bd->type != BDT_RAM || ram->fs_type != FSt_REDSEA)
    return;
  const char *paths[][2]{
      {consumer, ram_consumer},
      {"::/LateImportProvider.BIN", "B:/LateImportProvider.BIN"}};
  for (const auto &path : paths) {
    size_t size = 0, read_size = 0;
    auto *source = FileReadCpp(path[0], &size, nullptr);
    uint8_t *read = nullptr;
    bool okay = source && size && FileWriteCpp(path[1], source, size, 0, 0) > 0;
    if (okay) {
      read = FileReadCpp(path[1], &read_size, nullptr);
      okay = read && read_size == size;
      for (size_t i = 0; okay && i < size; i++)
        okay = read[i] == source[i];
    }
    Free(read);
    Free(source);
    if (!okay)
      return;
  }
  auto *saved = DirCurCpp(CurrentTask(), CurrentTask());
  if (!saved)
    return;
  SerialPutS(marker);
  BootFileProgramReport(dvd, probe);
  CdCpp(saved, false);
  Free(saved);
}

static void BootISOReport(const CDrv &dv)
{
  CRedSeaDirEntry entry;
  size_t prefix;
  auto *source = MountedDrive('B');
  if (!source || !RedSeaFileLookup(dv, "/RedSeaISOProbe.HC", false, false,
                                  entry, prefix))
    return;

  // Keep the fixed-size file-operation test drive intact. Reserve space for
  // both source volumes plus the ISO headers and directory/bitmap overhead.
  auto *bd = BlkDevNextFreeSlotCpp('A', BDT_RAM);
  bd->max_blk = dv.size + source->size + 1024 - 1;
  if (BlkDevAddCpp(bd, INT64_MIN, false, true) != 1)
    return;
  auto run = BootFileProgramReport(dv, "/RedSeaISOProbe.HC");
  if (auto *ram = MountedDrive('A'); ram && run.okay) {
    BootGuestFileReport(*ram, "/GuestBuild.ISO.C");
    BootGuestFileReport(*ram, "/GuestData.ISO.C");
  }
}

static void BootStreamReport(const CDrv &dv)
{
  auto run = BootFileProgramReport(dv, "/StreamProbe.HC");
  if (!run.okay)
    return;
  SerialPutS("UnholyOS: source file result ");
  SerialPutHex(run.value);
  SerialPutS("\r\n");
  auto format = ExePutS(
      "I64 stream_bad_fmt, stream_bad_source;"
      "stream_bad_fmt=\"%d\";"
      "stream_bad_source=\"#exe { StreamPrint(stream_bad_fmt); };\";",
      nullptr, 0);
  auto *cc_head = reinterpret_cast<CCmpCtrl *>(&adam_task->next_cc);
  auto *except_head = reinterpret_cast<CExcept *>(&adam_task->next_except);
  auto data_used = adam_task->data_heap->used_u8s;
  auto code_used = adam_task->code_heap->used_u8s;
  auto invalid = ExePutS("#exe { 1 + ; };", nullptr, 0);
  auto thrown = ExePutS("#exe { StreamPrint(stream_bad_fmt); };", nullptr, 0);
  auto nested = ExePutS("ExePutS(stream_bad_source);", nullptr, 0);
  auto recovery = ExePutS("StreamOuter(3)+stream_result;", nullptr, 0);
  bool clean = adam_task->last_cc == cc_head &&
               adam_task->next_cc == cc_head &&
               adam_task->last_except == except_head &&
               adam_task->next_except == except_head &&
               adam_task->data_heap->used_u8s == data_used &&
               adam_task->code_heap->used_u8s == code_used;
  SerialPutS("UnholyOS: stream checks ");
  SerialPutHex((run.okay && format.okay && run.value == 164) |
               ((!invalid.okay && !invalid.exception) << 1) |
               ((!thrown.okay && thrown.exception == STR_PRINT_ERROR &&
                 !nested.okay && nested.exception == STR_PRINT_ERROR) << 2) |
               ((recovery.okay && recovery.value == 164 && clean) << 3));
  SerialPutS("\r\n");
}

static void BootMemoryReport(const CDrv &dv)
{
  if (!BootFileProgramReport(dv, "/MemoryProbe.HC").okay)
    return;
  auto flag = sys_var_init_flag, value = sys_var_init_val;
  sys_var_init_flag = 1;
  sys_var_init_val = 0xA5;
  auto fill = ExePutS("U16 probe_filled[2]; probe_filled[0]+probe_filled[1];",
                      nullptr, 0);
  sys_var_init_flag = flag;
  sys_var_init_val = value;
  auto call = ExePutS("PtrNarrow(255);", nullptr, 0);
  bool call_type = call.okay && call.value == 255 &&
                   adam_task->answer_type == RT_I64;
  auto byte = ExePutS("probe_byte;", nullptr, 0);
  bool byte_type = byte.okay && byte.value == UINT64_MAX &&
                   adam_task->answer_type == RT_I64;
  auto data_used = adam_task->data_heap->used_u8s;
  auto code_used = adam_task->code_heap->used_u8s;
  auto global = ExePutS("I32 probe_bad[2][-1];", nullptr, 0);
  auto local = ExePutS("I64 ProbeBad() { U16 buffer[3][-1]; return 0; }",
                       nullptr, 0);
  auto *table = adam_task->hash_table;
  bool rejected = !global.okay && !local.okay &&
                  !HashFind("probe_bad", table, HTT_GLBL_VAR) &&
                  !HashFind("ProbeBad", table, HTT_FUN);
  bool clean = adam_task->data_heap->used_u8s == data_used &&
               adam_task->code_heap->used_u8s == code_used;
  SerialPutS("UnholyOS: memory type checks ");
  SerialPutHex((fill.okay && fill.value == 2 * 0xA5A5) |
               ((call_type && byte_type) << 1) | (rejected << 2) | (clean << 3));
  SerialPutS("\r\n");
}

static void BootAggregateReport(const CDrv &dv)
{
  if (!BootFileProgramReport(dv, "/AggregateProbe.HC").okay)
    return;
  auto flag = sys_var_init_flag, value = sys_var_init_val;
  sys_var_init_flag = 1;
  sys_var_init_val = 0xA5;
  auto init = ExePutS("class AggBaseFill {U16 base;};"
                       "class AggLeafFill:AggBaseFill {U8 leaf;};"
                       "AggLeafFill agg_leaf={7}; agg_leaf.base*256+agg_leaf.leaf;",
                       nullptr, 0);
  sys_var_init_flag = flag;
  sys_var_init_val = value;
  auto fwd = ExePutS("extern class AggPartial;", nullptr, 0);
  auto *table = adam_task->hash_table;
  auto *pending = HashFind("AggPartial", table, HTT_CLASS);
  auto data_used = adam_task->data_heap->used_u8s;
  auto code_used = adam_task->code_heap->used_u8s;
  auto malformed = ExePutS("class AggPartial {U8 first; I16 bad[-1];};",
                           nullptr, 0);
  auto omitted = ExePutS("U16 agg_bad_array[]={1};", nullptr, 0);
  auto stat = ExePutS("I64 AggBadStatic() { static I16 a[2]={1}; return 0; }",
                       nullptr, 0);
  auto *still_pending = reinterpret_cast<CHashClass *>(
      HashFind("AggPartial", table, HTT_CLASS));
  bool clean = adam_task->data_heap->used_u8s == data_used &&
               adam_task->code_heap->used_u8s == code_used &&
               !HashFind("agg_bad_array", table, HTT_GLBL_VAR) &&
               !HashFind("AggBadStatic", table, HTT_FUN);
  bool pending_ok = fwd.okay && !malformed.okay && still_pending &&
                    &still_pending->sym.hash == pending &&
                    (still_pending->flags & CF_EXTERN) && !still_pending->size;
  auto retry = ExePutS("class AggPartial {U16 ready;}; sizeof(AggPartial);",
                        nullptr, 0);
  bool reused = HashFind("AggPartial", table, HTT_CLASS) == pending;
  SerialPutS("UnholyOS: aggregate checks ");
  SerialPutHex((init.okay && init.value == 0xA507A5) | (pending_ok << 1) |
               ((!omitted.okay && !stat.okay && clean) << 2) |
               ((retry.okay && retry.value == 2 && reused) << 3));
  SerialPutS("\r\n");
}

static void BootClassRecordsReport(const CDrv &dv)
{
  if (!BootFileProgramReport(dv, "/ClassRecordsProbe.HC").okay)
    return;
  constexpr auto *name = "CClassRecordsNativeRetry";
  auto *table = adam_task->hash_table;
  uint64_t checks = 0;
  if (!HashFind(name, table, HTT_CLASS)) {
    auto data_before = adam_task->data_heap->used_u8s;
    auto code_before = adam_task->code_heap->used_u8s;
    auto forward =
        ExePutS("extern class CClassRecordsNativeRetry;", nullptr, 0);
    auto *cls =
        reinterpret_cast<CHashClass *>(HashFind(name, table, HTT_CLASS));
    if (cls) {
      auto *sentinel =
          reinterpret_cast<CMemberLst *>(&cls->member_lst_and_root);
      if (forward.okay &&
          MSize(cls) == sizeof(CHashClass) * (PTR_STARS_NUM + 1) &&
          (cls->flags & CF_EXTERN) && !cls->size && !cls->member_cnt &&
          !cls->member_lst_and_root && cls->last_in_member_lst == sentinel)
        checks |= 1;
      auto data_forward = adam_task->data_heap->used_u8s;
      auto code_forward = adam_task->code_heap->used_u8s;
      auto invalid = ExePutS("class CClassRecordsNativeRetry {"
                             "U8 first; I16 bad[-1];};",
                             nullptr, 0);
      if (!invalid.okay)
        checks |= 2;
      bool reset = HashFind(name, table, HTT_CLASS) == &cls->sym.hash &&
                   (cls->flags & CF_EXTERN) && !cls->size && !cls->member_cnt &&
                   !cls->member_lst_and_root && !cls->member_class_base_root &&
                   cls->last_in_member_lst == sentinel;
      if (reset)
        checks |= 4;
      if (adam_task->data_heap->used_u8s == data_forward &&
          adam_task->code_heap->used_u8s == code_forward)
        checks |= 8;
      if (!invalid.okay && reset) {
        auto retry = ExePutS("class CClassRecordsNativeRetry {"
                             "U8 left; I64 right;};"
                             "sizeof(CClassRecordsNativeRetry);",
                             nullptr, 0);
        auto *left = cls->member_lst_and_root;
        auto *right = left ? left->next : nullptr;
        if (retry.okay && retry.value == 9 &&
            HashFind(name, table, HTT_CLASS) == &cls->sym.hash &&
            !(cls->flags & CF_EXTERN) && cls->size == 9 &&
            cls->member_cnt == 2 && left && right && left->str && right->str &&
            !StrCmpCpp(reinterpret_cast<const uint8_t *>(left->str),
                       reinterpret_cast<const uint8_t *>("left")) &&
            !StrCmpCpp(reinterpret_cast<const uint8_t *>(right->str),
                       reinterpret_cast<const uint8_t *>("right")) &&
            cls->member_lst_and_root == left && left->next == right &&
            !right->next && cls->last_in_member_lst == right)
          checks |= 16;
      }
      if (HashFind(name, table, HTT_CLASS) == &cls->sym.hash) {
        HashRemove(&cls->sym.hash, table);
        HashDel(&cls->sym.hash);
        if (!HashFind(name, table, HTT_CLASS))
          checks |= 32;
      }
    }
    if (adam_task->data_heap->used_u8s == data_before)
      checks |= 64;
    if (adam_task->code_heap->used_u8s == code_before)
      checks |= 128;
  }
  SerialPutS("UnholyOS: class record recovery checks ");
  SerialPutHex(checks);
  SerialPutS("\r\n");
}

static void BootCompoundReport(const CDrv &dv)
{
  if (!BootFileProgramReport(dv, "/CompoundProbe.HC").okay)
    return;
  auto data_used = adam_task->data_heap->used_u8s;
  auto code_used = adam_task->code_heap->used_u8s;
  auto invalid = ExePutS("I64 CompoundBad() { 2+=3; return 0; }", nullptr, 0);
  auto clean = adam_task->data_heap->used_u8s == data_used &&
               adam_task->code_heap->used_u8s == code_used;
  auto *symbol = HashFind("CompoundBad", adam_task->hash_table, HTT_FUN);
  SerialPutS("UnholyOS: compound checks ");
  SerialPutHex(!invalid.okay && !symbol && clean);
  SerialPutS("\r\n");
}

static void BootProbeReport(const CDrv &dv, CTask &task, const char *path,
                            const char *symbol, const char *label)
{
  auto *probe = Load(dv, path, task, LDF_JUST_LOAD);
  if (!probe || !LoadPass2(*probe))
    return;
  auto *entry = HashFind(symbol, task.hash_table, HTT_EXPORT_SYS_SYM);
  if (!entry)
    return;
  uint64_t result;
  MemCpy(&result,
         reinterpret_cast<const void *>(
             reinterpret_cast<CHashExport *>(entry)->val),
         sizeof(result));
  SerialPutS(label);
  SerialPutHex(result);
  SerialPutS("\r\n");
}

static void BootCmpReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram || !BootFileProgramReport(dvd, "/CmpProbeRunner.HC").okay)
    return;
  auto *file = HashFind("CmpProbeResult", task.hash_table, HTG_TYPE_MASK);
  auto *rejected = HashFind("CmpStaleExport", task.hash_table, HTG_TYPE_MASK);
  SerialPutS(file || rejected ? "UnholyOS: early AOT symbols\r\n"
                             : "UnholyOS: AOT symbols isolated\r\n");
  size_t size;
  auto *map = FileRead(*ram, "/CmpOutput.MAP.Z", size, task.data_heap);
  if (map) {
    SerialPutS("UnholyOS: AOT source map\r\n");
    SerialPutS(reinterpret_cast<const char *>(map));
    Free(map);
  }
  BootProbeReport(*ram, task, "/CmpOutput.BIN.Z", "CmpProbeResult",
                  "UnholyOS: AOT result ");
  SerialPutS("UnholyOS: executing /CmpPrint.BIN.Z\r\n");
  auto *print = Load(*ram, "/CmpPrint.BIN.Z", task, LDF_JUST_LOAD);
  if (print && LoadPass2(*print))
    SerialPutS("UnholyOS: finished /CmpPrint.BIN.Z, checks 0x0000000000000001\r\n");
  BootGuestFileReport(*ram, "/CmpOutput.BIN.Z");
}

static CHashImport *BootPendingImport(CTask &task, const char *module_name,
                                      const char *name)
{
  auto *module = reinterpret_cast<CHashGeneric *>(
      HashSingleTableFind(module_name, task.hash_table, HTT_MODULE));
  auto *pending = reinterpret_cast<CHashImport *>(
      HashSingleTableFind(name, task.hash_table, HTT_IMPORT_SYS_SYM));
  if (!module || !module->user_data0 || !pending)
    return nullptr;
  auto *image = reinterpret_cast<const uint8_t *>(module->user_data0);
  CBinFile header;
  MemCpy(&header, image, sizeof(header));
  if (pending->module_base != image + sizeof(header) ||
      pending->module_header_entry < image + header.patch_table_offset ||
      pending->module_header_entry > image + header.file_size - 6)
    return nullptr;
  return pending;
}

static void BootImportReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram || !BootFileProgramReport(dvd, "/ImportBuild.HC").okay)
    return;
  auto *caller = Load(*ram, "/ImportCaller.BIN.Z", task, LDF_JUST_LOAD);
  if (!caller || !BootPendingImport(task, "/ImportCaller", "NativeLinkAdd") ||
      !BootPendingImport(task, "/ImportCaller", "NativeLinkBias"))
    return;
  if (!Load(*ram, "/ImportProvider.BIN.Z", task) ||
      HashSingleTableFind("NativeLinkAdd", task.hash_table,
                          HTT_IMPORT_SYS_SYM) ||
      HashSingleTableFind("NativeLinkBias", task.hash_table,
                          HTT_IMPORT_SYS_SYM) ||
      !LoadPass2(*caller))
    return;
  auto *entry = HashFind("NativeLinkDateResult", task.hash_table,
                          HTT_EXPORT_SYS_SYM);
  uint64_t date;
  MemCpy(&date, SYS_COMPILE_TIME, sizeof(date));
  if (entry && date == *reinterpret_cast<const uint64_t *>(
                           reinterpret_cast<const CHashExport *>(entry)->val))
    SerialPutS("UnholyOS: AOT system alias matched\r\n");
  auto declarations = ExePutS("extern I64 NativeLateFn(I64 value);"
                              "extern I64 NativeLateData;", nullptr, 0);
  if (!declarations.okay)
    return;
  auto *late = Load(*ram, "/ImportLate.BIN.Z", task, LDF_JUST_LOAD);
  if (!late || !BootPendingImport(task, "/ImportLate", "NativeLateFn") ||
      !BootPendingImport(task, "/ImportLate", "NativeLateData") ||
      !BootFileProgramReport(dvd, "/ImportExtern.HC").okay ||
      HashSingleTableFind("NativeLateFn", task.hash_table,
                          HTT_IMPORT_SYS_SYM) ||
      HashSingleTableFind("NativeLateData", task.hash_table,
                          HTT_IMPORT_SYS_SYM) ||
      !LoadPass2(*late))
    return;
  auto missing = ExePutS("extern I64 MissingNativeExtern(I64 n);"
                         "MissingNativeExtern(1);", nullptr, 0);
  auto illegal = ExePutS("import I64 BadNativeImport;", nullptr, 0);
  if (!missing.okay && missing.exception == 0x7478456665646E55 &&
      !illegal.okay && !HashFind("BadNativeImport", task.hash_table, HTG_TYPE_MASK))
    SerialPutS("UnholyOS: extern and import rejection matched\r\n");
  BootGuestFileReport(*ram, "/ImportCaller.BIN.Z");
  BootGuestFileReport(*ram, "/ImportProvider.BIN.Z");
}

static void BootAsmReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram || !BootFileProgramReport(dvd, "/AsmBuild.HC").okay)
    return;
  BootFileProgramReport(dvd, "/DivByHand.HC");
  BootFileProgramReport(dvd, "/AsmHelloWorld.HC");
  BootFileProgramReport(dvd, "/MulByHand.HC");
  BootFileProgramReport(dvd, "/PutDec.HC");
  BootFileProgramReport(dvd, "/AsmAndC3.HC");
  BootFileProgramReport(dvd, "/BuzzFizz.HC");
  BootFileProgramReport(dvd, "/InlineAsmProbe.HC");
  BootFileProgramReport(dvd, "/GotoProbe.HC");
  BootFileProgramReport(dvd, "/OpcodeProbe.HC");
  auto goto_missing = ExePutS("U0 GotoMissing() { goto missing; }", nullptr, 0);
  auto goto_duplicate = ExePutS(
      "U0 GotoDuplicate() { duplicate: asm { duplicate: NOP } }", nullptr, 0);
  if (!goto_missing.okay && !goto_duplicate.okay &&
      !HashFind("GotoMissing", task.hash_table, HTT_FUN) &&
      !HashFind("GotoDuplicate", task.hash_table, HTT_FUN))
    SerialPutS("UnholyOS: goto rejected missing and duplicate labels\r\n");
  auto rejected = ExePutS("asm { _ASM_REJECTED:: LOOP @@0 }", nullptr, 0);
  auto inline_rejected = ExePutS(
      "U0 InlineAsmRejected() { asm { _INLINE_ASM_REJECTED:: LOOP @@0 } }",
      nullptr, 0);
  if (!rejected.okay && !inline_rejected.okay &&
      !HashFind("_ASM_REJECTED", task.hash_table, HTT_EXPORT_SYS_SYM) &&
      !HashFind("_INLINE_ASM_REJECTED", task.hash_table, HTT_EXPORT_SYS_SYM) &&
      !HashFind("InlineAsmRejected", task.hash_table, HTT_FUN))
    SerialPutS("UnholyOS: asm rejected unresolved local\r\n");
  const char *paths[]{"/AsmProbe.BIN.Z", "/DivByHand.BIN.Z",
                      "/InlineAsmProbe.BIN.Z", "/GotoProbe.BIN.Z",
                      "/OpcodeProbe.BIN.Z"};
  for (const char *path : paths) {
    SerialPutS("UnholyOS: executing ");
    SerialPutS(path);
    SerialPutS("\r\n");
    auto *module = Load(*ram, path, task, LDF_JUST_LOAD);
    if (!module || !LoadPass2(*module))
      return;
    SerialPutS("UnholyOS: finished ");
    SerialPutS(path);
    SerialPutS(", checks 0x0000000000000001\r\n");
    BootGuestFileReport(*ram, path);
  }

  constexpr uint8_t mode16[]{0xB8,0x34,0x12,0x66,0xBA,0xEF,0xCD,0xAB,0x89,
                            0xCD,0x10,0xC3};
  constexpr uint8_t mode32[]{0x66,0xB8,0x78,0x56,0xBA,0x78,0x56,0x34,0x12,0xC3};
  auto *a = reinterpret_cast<const CHashExport *>(
      HashFind("_ASM_MODE16", task.hash_table, HTT_EXPORT_SYS_SYM));
  auto *b = reinterpret_cast<const CHashExport *>(
      HashFind("_ASM_MODE32", task.hash_table, HTT_EXPORT_SYS_SYM));
  auto *c = reinterpret_cast<const CHashExport *>(
      HashFind("_ASM_WORK", task.hash_table, HTT_EXPORT_SYS_SYM));
  auto matches = [](const CHashExport *s, const uint8_t *bytes, size_t count) {
    if (!s)
      return false;
    auto *code = reinterpret_cast<const uint8_t *>(s->val);
    for (size_t i = 0; i < count; i++)
      if (code[i] != bytes[i])
        return false;
    return true;
  };
  if (c && !(c->val & 15) && matches(a, mode16, sizeof(mode16)) &&
      matches(b, mode32, sizeof(mode32)))
    SerialPutS("UnholyOS: asm opcode modes and alignment matched\r\n");
  constexpr uint8_t table16[]{0x66, 0x90, 0x9C, 0x99, 0x67, 0x8B, 0x03, 0xC3};
  constexpr uint8_t table32[]{0x66, 0x90, 0x66, 0x9C, 0x66,
                              0x99, 0x66, 0x8B, 0x03, 0xC3};
  auto *r16 = reinterpret_cast<const CHashExport *>(
      HashFind("_OPCODE_16", task.hash_table, HTT_EXPORT_SYS_SYM));
  auto *r32 = reinterpret_cast<const CHashExport *>(
      HashFind("_OPCODE_32", task.hash_table, HTT_EXPORT_SYS_SYM));
  constexpr uint8_t table_seg[]{0x65, 0x4A, 0x8B, 0x04, 0xC2,
                                0x64, 0x8B, 0x04, 0x8A, 0xC3};
  auto *seg = reinterpret_cast<const CHashExport *>(
      HashFind("_OPCODE_SEG", task.hash_table, HTT_EXPORT_SYS_SYM));
  if (matches(r16, table16, sizeof(table16)) &&
      matches(r32, table32, sizeof(table32)) &&
      matches(seg, table_seg, sizeof(table_seg)))
    SerialPutS("UnholyOS: opcode table mode bytes matched\r\n");
}

static bool BootAsmBranchCheck(const CTask &task)
{
  constexpr struct
  {
    const char *name;
    size_t offset, size;
    uint8_t bytes[5];
    uint64_t result;
  } checks[]{
      {"_BRANCH_LITERAL", 0, 4, {0xEB, 2, 0xCC, 0xCC}, 41},
      {"_BRANCH_FORWARD", 0, 2, {0xEB, 0x7F}, 42},
      {"_BRANCH_BACKWARD", 128, 2, {0xEB, 0x80}, 43},
      {"_BRANCH_DWORD", 0, 5, {0xE9, 0, 1, 0, 0}, 44},
      {"_BRANCH_COND", 2, 4, {0x74, 2, 0xCC, 0xCC}, 45},
      {"_BRANCH_WORD", 0, 3, {0xE9, 0, 1}, 0},
  };
  for (const auto &check : checks) {
    auto *symbol = reinterpret_cast<const CHashExport *>(
        HashFind(check.name, task.hash_table, HTT_EXPORT_SYS_SYM));
    if (!symbol)
      return false;
    auto *code = reinterpret_cast<const uint8_t *>(symbol->val);
    for (size_t i = 0; i < check.size; i++)
      if (code[check.offset + i] != check.bytes[i])
        return false;
    uint64_t value;
    if (check.result &&
        (!CallHolyC0Checked(code, &value) || value != check.result))
      return false;
  }
  return true;
}

static void BootAsmBranchReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram || !BootFileProgramReport(dvd, "/AsmBranchProbe.HC").okay ||
      !BootAsmBranchCheck(task))
    return;
  SerialPutS("UnholyOS: JIT branch values and bytes matched\r\n");

  auto forward = ExePutS("asm { _BRANCH_FAR_FORWARD:: JMP @@end "
                         "DU8 128 DUP (0); @@end: RET }",
                         nullptr, 0);
  auto backward = ExePutS("asm { _BRANCH_FAR_BACKWARD:: @@back: "
                          "DU8 127 DUP (0); JMP @@back }",
                          nullptr, 0);
  if (!forward.okay && !backward.okay &&
      !HashFind("_BRANCH_FAR_FORWARD", task.hash_table, HTT_EXPORT_SYS_SYM) &&
      !HashFind("_BRANCH_FAR_BACKWARD", task.hash_table, HTT_EXPORT_SYS_SYM))
    SerialPutS("UnholyOS: short branches rejected out-of-range targets\r\n");

  constexpr const char *path = "/AsmBranchProbe.BIN.Z";
  auto *mod = Load(*ram, path, task, LDF_JUST_LOAD);
  if (mod && LoadPass2(*mod) && BootAsmBranchCheck(task)) {
    SerialPutS("UnholyOS: AOT branch values and bytes matched\r\n");
    BootGuestFileReport(*ram, path);
  }

  constexpr const char *imports = "/AsmBranchImport.BIN.Z";
  mod = Load(*ram, imports, task, LDF_JUST_LOAD | LDF_SILENT);
  if (!mod)
    return;
  auto *entry = reinterpret_cast<const CHashExport *>(
      HashFind("_BRANCH_IMPORT", task.hash_table, HTT_EXPORT_SYS_SYM));
  if (!entry)
    return;
  auto target = ExePutS("asm { ORG _BRANCH_IMPORT_BODY _BR_PATCH:: "
                        "MOV RAX,46 RET }",
                        nullptr, 0);
  constexpr uint8_t bytes[]{0xEB, 8, 0xE9, 5, 0, 0xE9, 0, 0, 0, 0};
  auto *code = reinterpret_cast<const uint8_t *>(entry->val);
  for (size_t i = 0; i < sizeof(bytes); i++)
    if (code[i] != bytes[i])
      return;
  uint64_t value;
  if (target.okay && LoadPass2(*mod) && CallHolyC0Checked(code, &value) &&
      value == 46) {
    SerialPutS("UnholyOS: short and near branch imports matched\r\n");
    BootGuestFileReport(*ram, imports);
  }
}

static void BootSchedulerReport(const CDrv &dvd)
{
  constexpr char source[] = "/SchedulerProbe.HC";
  constexpr char path[] = "/SchedulerProbe.BIN.Z";
  if (!BootFileProgramReport(dvd, source).okay)
    return;
  auto *ram = MountedDrive('B');
  if (!ram || !ExePutS(
      "Cmp(\"::/SchedulerProbe.HC\",,\"B:/SchedulerProbe.BIN.Z\");", nullptr, 0).okay)
    return;
  SerialPutS("UnholyOS: executing /SchedulerProbe.BIN.Z\r\n");
  bool okay = Load(*ram, path, *adam_task) != nullptr;
  SerialPutS("UnholyOS: finished /SchedulerProbe.BIN.Z, checks ");
  SerialPutHex(okay);
  SerialPutS("\r\n");
  if (!okay)
    return;
  SleepCpp(2 * DYING_JIFFIES + 10);
  _YIELD();
  auto *cpu = CurrentCPU();
  if (cpu->next_dying == reinterpret_cast<CTaskDying *>(&cpu->next_dying) &&
      adam_task->next_task == sys_winmgr_task &&
      adam_task->last_task == sys_winmgr_task &&
      sys_winmgr_task->next_task == adam_task &&
      sys_winmgr_task->last_task == adam_task)
    SerialPutS("UnholyOS: dead tasks reaped\r\n");
  BootGuestFileReport(*ram, path);
}

static void BootJobReport(const CDrv &dvd)
{
  constexpr char source[] = "/JobProbe.HC", path[] = "/JobProbe.BIN.Z";
  if (!BootFileProgramReport(dvd, source).okay)
    return;
  auto *ram = MountedDrive('B');
  if (!ram || !ExePutS("Cmp(\"::/JobProbe.HC\",,\"B:/JobProbe.BIN.Z\");",
                       nullptr, 0).okay)
    return;
  SerialPutS("UnholyOS: executing /JobProbe.BIN.Z\r\n");
  bool okay = Load(*ram, path, *adam_task) != nullptr;
  SerialPutS("UnholyOS: finished /JobProbe.BIN.Z, checks ");
  SerialPutHex(okay);
  SerialPutS("\r\n");
  if (okay)
    BootGuestFileReport(*ram, path);
}

static void BootKeyboardReport(const CDrv &dvd)
{
  auto old_debug = DbgModeCpp(false);
  BootFileProgramReport(dvd, "/KeyboardProbe.HC");
  auto level = SYS_RUN_LEVEL;
  SYS_RUN_LEVEL |= RLF_DOC;
  BootFileProgramReport(dvd, "/MsgLoop.HC");
  SYS_RUN_LEVEL = level;
  DbgModeCpp(old_debug);
}

static void BootSoundReport(const CDrv &dvd, CTask &task)
{
  auto start = __atomic_load_n(&cnts.jiffies, __ATOMIC_RELAXED);
  auto freq = cnts.HPET_freq;
  auto hpet_start = freq ? HPET() : 0;
  if (!BootFileProgramReport(dvd, "/SoundProbe.HC").okay)
    return;
  auto elapsed = __atomic_load_n(&cnts.jiffies, __ATOMIC_RELAXED) - start;
  bool timed = elapsed >= 700 && (!freq || HPET() - hpet_start >= freq * 13 / 10);
  if (timed && !(InU8(0x61) & 3) && !scrncast.ona)
    SerialPutS("UnholyOS: beeps completed and stopped\r\n");

  SndCpp(60);
  bool enabled = (InU8(0x61) & 3) == 3 && scrncast.ona == 60;
  auto &snd_lock = sys_semas[SEMA_SND].flags;
  __atomic_fetch_or(&snd_lock, 1, __ATOMIC_ACQUIRE);
  SndCpp(0);
  bool contended = (InU8(0x61) & 3) == 3 && scrncast.ona == 60;
  SndRstCpp();
  bool reset = !(InU8(0x61) & 3) && !scrncast.ona && !(snd_lock & 1);
  auto initial_mute = MuteCpp(1);
  SndCpp(60);
  bool muted = !(InU8(0x61) & 3) && !scrncast.ona && IsMuteCpp();
  auto restored = MuteCpp(initial_mute);
  if (enabled && contended && reset && muted && restored &&
      IsMuteCpp() == initial_mute)
    SerialPutS("UnholyOS: speaker gate, mute and reset matched\r\n");

  auto *ram = MountedDrive('B');
  if (!ram)
    return;
  auto compiled = ExePutS(
      "Cmp(\"::/SoundRecord.HC\",,\"B:/SoundRecord.BIN.Z\");", nullptr, 0);
  if (!compiled.okay || compiled.value)
    return;
  auto *mod = Load(*ram, "/SoundRecord.BIN.Z", task, LDF_JUST_LOAD);
  if (!mod)
    return;
  auto old_debug = DbgModeCpp(false);
  bool okay = LoadPass2(*mod);
  DbgModeCpp(old_debug);
  auto &head = scrncast.snd_head;
  constexpr int8_t notes[]{0, 60, 60, 0};
  unsigned count = 0;
  uint64_t last = head.tS;
  while (head.next != &head) {
    auto *entry = head.next;
    okay = okay && count < sizeof(notes) && entry->ona == notes[count] &&
           entry->tS >= last;
    count++;
    last = entry->tS;
    QueRem(*entry);
    Free(entry);
  }
  auto *fmt = scrncast.print_fmt;
  if (okay && count == sizeof(notes) && !scrncast.record &&
      scrncast.just_audio && fmt &&
      !StrCmpCpp(reinterpret_cast<const uint8_t *>(fmt),
                 reinterpret_cast<const uint8_t *>("B:/Tmp/%X.GR"))) {
    SerialPutS("UnholyOS: sound event queue and default format matched\r\n");
    BootGuestFileReport(*ram, "/SoundRecord.BIN.Z");
  }
  Free(fmt);
  scrncast.print_fmt = nullptr;
  old_debug = DbgModeCpp(false);
  if (BootFileProgramReport(dvd, "/AUProbe.HC").okay)
    BootGuestFileReport(*ram, "/AUProbe.AU");
  if (BootFileProgramReport(dvd, "/MusicProbe.HC").okay)
    BootGuestFileReport(*ram, "/MusicProbe.AU");
  DbgModeCpp(old_debug);
}

static void BootAsmListingReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram)
    return;
  constexpr const char *path = "/AsmListingProbe.HC";
  size_t size;
  auto *src = FileRead(dvd, path, size, task.data_heap);
  if (!src)
    return;
  SerialPutS("UnholyOS: executing /AsmListingProbe.HC\r\n");
  auto raw = ExePutS(reinterpret_cast<const char *>(src), path, 0);
  Free(src);
  if (!raw.okay)
    return;
  SerialPutS(
      "UnholyOS: finished /AsmListingProbe.HC, checks 0x0000000000000001\r\n");
  auto called = ExePutS("Call(_ASM_LIST_VALUES);", nullptr, 0);
  if (!called.okay || called.value != 42)
    return;

  SerialPutS("UnholyOS: executing listing Cmp\r\n");
  auto run_level = SYS_RUN_LEVEL;
  SYS_RUN_LEVEL |= RLF_DOC;
  auto built =
      ExePutS("Cmp(\"::/AsmListingProbe.HC\",,\"B:/AsmListingProbe.BIN.Z\");",
              nullptr, 0);
  SYS_RUN_LEVEL = run_level;
  if (!built.okay || built.value)
    return;
  SerialPutS("UnholyOS: finished listing Cmp\r\n");
  auto *module = Load(*ram, "/AsmListingProbe.BIN.Z", task, LDF_JUST_LOAD);
  if (!module || !LoadPass2(*module))
    return;
  called = ExePutS("Call(_ASM_LIST_VALUES);", nullptr, 0);
  if (called.okay && called.value == 42) {
    SerialPutS("UnholyOS: listed module returned 42\r\n");
    BootGuestFileReport(*ram, "/AsmListingProbe.BIN.Z");
  }
}

static void BootFixedAsmReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  constexpr uint8_t payload[]{0xB8, 42, 0, 0, 0, 0xC3};
  if (!ram ||
      !RedSeaFileWrite(*ram, "/FixedPayload.BIN", payload, sizeof(payload), 0,
                       0) ||
      !BootFileProgramReport(dvd, "/FixedAsm.HC").okay)
    return;

  auto symbol = [&](const char *name) {
    return reinterpret_cast<const CHashExport *>(
        HashFind(name, task.hash_table, HTT_EXPORT_SYS_SYM));
  };
  auto missing = ExePutS("asm { _FIXED_ASM_MISSING::"
                         " BINFILE \"B:/FixedMissing\"; RET }",
                         nullptr, 0);
  auto malformed = ExePutS("asm { _FIXED_ASM_BAD_FILE::"
                           " BINFILE \"B:/FixedPayload\" }",
                           nullptr, 0);
  auto *empty = symbol("_FIXED_ASM_MISSING");
  if (missing.okay && !malformed.okay && !symbol("_FIXED_ASM_BAD_FILE") &&
      empty && *reinterpret_cast<const uint8_t *>(empty->val) == 0xC3)
    SerialPutS("UnholyOS: BINFILE checked missing file and terminator\r\n");

  auto *jit = symbol("_FIXED_ASM_BYTES");
  if (!jit)
    return;
  auto rejected = ExePutS("asm { ORG fixed_asm_bytes _FIXED_ASM_REJECTED::"
                          " DU8 1; JMP @@missing }",
                          nullptr, 0);
  auto misplaced = ExePutS("asm { NOP ORG fixed_asm_bytes }", nullptr, 0);
  auto duplicate =
      ExePutS("asm { ORG fixed_asm_bytes ORG fixed_asm_bytes }", nullptr, 0);
  auto in_fun =
      ExePutS("U0 FixedAsmInFun() { asm { ORG fixed_asm_bytes } }", nullptr, 0);
  if (!rejected.okay && !misplaced.okay && !duplicate.okay && !in_fun.okay &&
      !symbol("_FIXED_ASM_REJECTED") &&
      *reinterpret_cast<const uint8_t *>(jit->val) == payload[0])
    SerialPutS("UnholyOS: invalid ORG left the destination intact\r\n");

  auto *dest = CAlloc(4096, task.code_heap);
  if (!dest)
    return;
  const uint64_t address = reinterpret_cast<uintptr_t>(dest);
  auto *src = MStrPrintCpp(
      "#define FIXED_IMAGE_ORG 0x%X\n#include \"::/FixedImage.HC\"\n", 1,
      &address);
  bool wrote = src && RedSeaFileWrite(*ram, "/FixedImageBuild.HC",
                                      reinterpret_cast<const uint8_t *>(src),
                                      StrLen(src), 0, 0);
  Free(src);
  if (!wrote)
    return;
  auto built = ExePutS("Cmp(\"B:/FixedImageBuild.HC\",,\"B:/FixedImage.BIN\");",
                       nullptr, 0);
  if (!built.okay || built.value)
    return;

  size_t file_size;
  auto *file = FileRead(*ram, "/FixedImage.BIN", file_size, task.data_heap);
  if (file && file_size >= sizeof(CBinFile)) {
    reinterpret_cast<CBinFile *>(file)->patch_table_offset = file_size;
    if (RedSeaFileWrite(*ram, "/FixedBad.BIN", file, file_size, 0, 0) &&
        !Load(*ram, "/FixedBad.BIN", task, LDF_JUST_LOAD) &&
        !symbol("_FIXED_IMAGE") && !*reinterpret_cast<uint64_t *>(dest))
      SerialPutS("UnholyOS: rejected malformed fixed image before copying\r\n");
  }
  Free(file);
  SerialPutS("UnholyOS: executing /FixedImage.BIN\r\n");
  auto *mod = Load(*ram, "/FixedImage.BIN", task, LDF_JUST_LOAD);
  auto *entry = symbol("_FIXED_IMAGE");
  auto *ptr = symbol("_FIXED_PTR");
  auto *body = symbol("_FIXED_BODY");
  uint64_t target = 0;
  if (ptr)
    MemCpy(&target, reinterpret_cast<const uint8_t *>(ptr->val),
           sizeof(target));
  auto &bfh = *reinterpret_cast<const CBinFile *>(dest);
  uint64_t result = 0;
  if (mod && bfh.org == address && bfh.patch_table_offset == sizeof(bfh) + 16 &&
      dest[sizeof(bfh)] == 0xEB && dest[sizeof(bfh) + 1] == 8 && entry &&
      entry->val == address + sizeof(bfh) && body && target == body->val &&
      LoadPass2(*mod) &&
      CallHolyC0Checked(reinterpret_cast<const uint8_t *>(entry->val),
                        &result) &&
      result == 42) {
    SerialPutS("fixed load 42\n");
    SerialPutS(
        "UnholyOS: finished /FixedImage.BIN, checks 0x0000000000000001\r\n");
    BootGuestFileReport(*ram, "/FixedImage.BIN");
  }
}

static void BootSwitchReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram || !BootFileProgramReport(dvd, "/SwitchBuild.HC").okay)
    return;
  BootFileProgramReport(dvd, "/NullCase.HC");
  BootFileProgramReport(dvd, "/SubSwitch.HC");
  BootFileProgramReport(dvd, "/SwitchProbe.HC");
  auto dup = ExePutS(
      "U0 DuplicateCase() { switch(2) { case 1...3: break; case 2: break; } }",
      nullptr, 0);
  if (!dup.okay && !HashFind("DuplicateCase", task.hash_table, HTT_FUN))
    SerialPutS("UnholyOS: switch rejected duplicate case\r\n");

  constexpr const char *path = "/SwitchProbe.BIN.Z";
  SerialPutS("UnholyOS: executing /SwitchProbe.BIN.Z\r\n");
  auto *module = Load(*ram, path, task, LDF_JUST_LOAD);
  if (!module || !LoadPass2(*module))
    return;
  SerialPutS(
      "UnholyOS: finished /SwitchProbe.BIN.Z, checks 0x0000000000000001\r\n");
  BootGuestFileReport(*ram, path);
}

static void BootModuleReport(const CDrv &dv, CTask &task)
{
  auto *caller = Load(dv, "/LoadCaller.BIN", task, LDF_JUST_LOAD);
  if (!caller || !BootPendingImport(task, "/LoadCaller", "LoadProbe"))
    return;
  if (!Load(dv, "/LoadProbe", task) ||
      HashSingleTableFind("LoadProbe", task.hash_table, HTT_IMPORT_SYS_SYM) ||
      !LoadPass2(*caller))
    return;
  const char *names[]{"LoadProbeValue", "LoadCallerValue", "LoadProbeAddress",
                      "LoadProbe",      "LoadProbeDate",   "LoadProbeCopyEnd",
                      "LoadProbeHeap"};
  uint64_t value[sizeof(names) / sizeof(names[0])];
  for (unsigned i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
    auto *entry = HashFind(names[i], task.hash_table, HTT_EXPORT_SYS_SYM);
    if (!entry)
      return;
    value[i] = reinterpret_cast<CHashExport *>(entry)->val;
  }
  uint64_t probe, called, address, date, end, expected_date, heap_value;
  MemCpy(&probe, reinterpret_cast<const void *>(value[0]), sizeof(probe));
  MemCpy(&called, reinterpret_cast<const void *>(value[1]), sizeof(called));
  MemCpy(&address, reinterpret_cast<const void *>(value[2]), sizeof(address));
  MemCpy(&date, reinterpret_cast<const void *>(value[4]), sizeof(date));
  MemCpy(&end, reinterpret_cast<const void *>(value[5]), sizeof(end));
  MemCpy(&heap_value, reinterpret_cast<const void *>(value[6]),
         sizeof(heap_value));
  MemCpy(&expected_date, SYS_COMPILE_TIME, sizeof(expected_date));
  auto *registered = HashFind("/LoadProbe", task.hash_table, HTT_MODULE);
  if (!registered)
    return;
  uintptr_t header = reinterpret_cast<CHashGeneric *>(registered)->user_data0;
  SerialPutS("UnholyOS: TOSB probe ");
  SerialPutHex(probe);
  SerialPutS(", caller ");
  SerialPutHex(called);
  SerialPutS(", relocated ");
  SerialPutHex(address == value[3]);
  SerialPutS(", aligned ");
  SerialPutHex(((header + BIN_HEADER_SIZE) & 127) == 0);
  SerialPutS(", kernel copy ");
  SerialPutHex(date == expected_date && end == value[4] + sizeof(date));
  SerialPutS(", heap value ");
  SerialPutHex(heap_value);
  SerialPutS(", heap address ");
  SerialPutHex(value[6]);
  SerialPutS("\r\n");
}

static void BootLateImportReport(const CDrv &dv, CTask &task)
{
  CRedSeaDirEntry file;
  // The common raw-pass probe must start with this import unresolved.
  if (RedSeaFileFind(dv, dv.root_clus, "LoadPass2Probe.HC", false, file) ||
      !RedSeaFileFind(dv, dv.root_clus, "LateImportConsumer.BIN", false, file))
    return;
  struct CImage
  {
    uintptr_t header, base, end, image_end, count, call;
  } first{}, provider{}, second{};
  auto inside = [](const CImage &s, uintptr_t address, size_t size) {
    return address >= s.base && address <= s.end && size <= s.end - address;
  };
  auto image = [&](CImage &s, const char *name) {
    auto *module = reinterpret_cast<CHashGeneric *>(
        HashSingleTableFind(name, task.hash_table, HTT_MODULE));
    if (!module || !module->user_data0)
      return false;
    s.header = module->user_data0;
    CBinFile header;
    MemCpy(&header, reinterpret_cast<const void *>(s.header), sizeof(header));
    if (header.bin_signature != BIN_SIGNATURE_VAL ||
        header.org != INVALID_PTR ||
        header.patch_table_offset < sizeof(header) ||
        header.patch_table_offset >= header.file_size ||
        header.file_size > UINTPTR_MAX - s.header)
      return false;
    s.base = s.header + sizeof(header);
    s.end = s.header + header.patch_table_offset;
    s.image_end = s.header + header.file_size;
    return true;
  };
  auto exports = [&](CImage &s) {
    auto *count = reinterpret_cast<CHashExport *>(HashSingleTableFind(
        "LateImportCount", task.hash_table, HTT_EXPORT_SYS_SYM));
    auto *call = reinterpret_cast<CHashExport *>(HashSingleTableFind(
        "LateImportCall", task.hash_table, HTT_EXPORT_SYS_SYM));
    if (!count || !call || !inside(s, count->val, 8) ||
        !inside(s, call->val, 1) || (count->val & 7))
      return false;
    s.count = count->val;
    s.call = call->val;
    return true;
  };
  auto pending_count = [&] {
    uint64_t count = 0;
    while (HashSingleTableFind("LateImportTarget", task.hash_table,
                               HTT_IMPORT_SYS_SYM, count + 1))
      ++count;
    return count;
  };
  auto value = [](uintptr_t address) {
    uint64_t result;
    MemCpy(&result, reinterpret_cast<const void *>(address), sizeof(result));
    return result;
  };
  auto resolved = [&](const CImage &s, uintptr_t site, uintptr_t target) {
    if (!inside(s, site, 4) || site <= s.base ||
        *reinterpret_cast<const uint8_t *>(site - 1) != 0xE8)
      return false;
    int32_t displacement;
    MemCpy(&displacement, reinterpret_cast<const void *>(site),
           sizeof(displacement));
    return site + 4 + displacement == target;
  };
  uint64_t checks = 0, default_count = 0, pending_default = 0, repeat_count = 0;
  uint64_t pending_repeat = 0, resolved_count = 0, pending_resolved = 0,
           result = 0;
  uint64_t again_count = 0, just_count = 0, pass1 = 0, pass2 = 0;
  auto run = [&] {
    auto *initial = Load(dv, "/LateImportConsumer.BIN", task, LDF_SILENT);
    if (!initial || !image(first, "/LateImportConsumer"))
      return;
    checks |= 1;
    if (!exports(first))
      return;
    default_count = value(first.count);
    pending_default = pending_count();
    if (default_count == 1)
      checks |= 2;
    auto *pending =
        BootPendingImport(task, "/LateImportConsumer", "LateImportTarget");
    if (!pending || pending_default != 1)
      return;
    const auto *record = pending->module_header_entry;
    if (reinterpret_cast<uintptr_t>(record) > first.image_end - 22 ||
        *record != IET_REL_I32 ||
        StrCmpCpp(record + 5,
                  reinterpret_cast<const uint8_t *>("LateImportTarget")))
      return;
    uint32_t offset;
    MemCpy(&offset, record + 1, sizeof(offset));
    const auto site = first.base + offset;
    if (!inside(first, site, 4))
      return;
    checks |= 4;
    if (!LoadPass2(*initial))
      return;
    repeat_count = value(first.count);
    pending_repeat = pending_count();
    if (repeat_count == 2 && pending_repeat == 1 &&
        pending->sym.hash.type == HTT_IMPORT_SYS_SYM &&
        HashSingleTableFind("LateImportTarget", task.hash_table,
                            HTT_IMPORT_SYS_SYM) == &pending->sym.hash)
      checks |= 8;
    if (!Load(dv, "/LateImportProvider.BIN", task, LDF_SILENT) ||
        !image(provider, "/LateImportProvider"))
      return;
    auto *target = reinterpret_cast<CHashExport *>(HashSingleTableFind(
        "LateImportTarget", task.hash_table, HTT_EXPORT_SYS_SYM));
    if (!target || !inside(provider, target->val, 1))
      return;
    checks |= 16;
    resolved_count = value(first.count);
    pending_resolved = pending_count();
    if (pending_resolved || pending->sym.hash.type != HTT_INVALID)
      return;
    if (resolved_count == 2)
      checks |= 32;
    if (!resolved(first, site, target->val))
      return;
    checks |= 64;
    if (CallHolyC0Checked(reinterpret_cast<const uint8_t *>(first.call),
                          &result) &&
        result == 42 && value(first.count) == 2)
      checks |= 128;
    if (!LoadPass2(*initial))
      return;
    again_count = value(first.count);
    if (again_count == 3)
      checks |= 256;
    auto *fresh =
        Load(dv, "/LateImportConsumer.BIN", task, LDF_SILENT | LDF_JUST_LOAD);
    if (!fresh || !image(second, "/LateImportConsumer") || !exports(second))
      return;
    if (second.header != first.header)
      checks |= 512;
    just_count = value(second.count);
    if (pending_count())
      return;
    if (!just_count)
      checks |= 1024;
    if (!LoadPass2(*fresh))
      return;
    pass1 = value(second.count);
    if (pass1 == 1)
      checks |= 2048;
    if (!LoadPass2(*fresh))
      return;
    pass2 = value(second.count);
    if (pass2 == 2)
      checks |= 4096;
    uint64_t fresh_result = 0;
    if (resolved(second, second.base + offset, target->val) &&
        value(first.count) == 3 &&
        CallHolyC0Checked(reinterpret_cast<const uint8_t *>(second.call),
                          &fresh_result) &&
        fresh_result == 42)
      checks |= 8192;
    if (first.count != second.count && first.call != second.call &&
        first.count - first.base == second.count - second.base &&
        first.call - first.base == second.call - second.base)
      checks |= 16384;
    if (!(first.base & 15) && !(provider.base & 15) && !(second.base & 15) &&
        (first.image_end <= provider.header ||
         provider.image_end <= first.header) &&
        (first.image_end <= second.header ||
         second.image_end <= first.header) &&
        (provider.image_end <= second.header ||
         second.image_end <= provider.header))
      checks |= 32768;
  };
  run();
  uint64_t args[]{default_count,  pending_default, repeat_count,
                  pending_repeat, resolved_count,  pending_resolved,
                  result,         again_count,     just_count,
                  pass1,          pass2,           checks};
  char text[512];
  SerialPutS(StrPrintJoin(
      text,
      "LI default %d %d\r\nLI repeat %d %d\r\nLI resolved %d %d\r\n"
      "LI call %d\r\nLI again %d\r\nLI just %d\r\nLI passes %d %d\r\n"
      "LI checks %X\r\nLI DONE\r\n",
      12, args));
}

static void BootHostModuleReport(const CDrv &dv, CTask &task)
{
  CRedSeaDirEntry file;
  if (!RedSeaFileFind(dv, dv.root_clus, "HostModuleProbe.BIN", false, file))
    return;
  struct CSample
  {
    uintptr_t header, base, end, image_end, result, anchor;
    uint64_t value, values[5], checks;
  } samples[2]{};
  auto take = [&](CSample &s) {
    if (!Load(dv, "/HostModuleProbe.BIN", task, LDF_SILENT))
      return;
    // The native loader returns an opaque module; its hash record names the BIN
    // header.
    auto *module = reinterpret_cast<CHashGeneric *>(
        HashFind("/HostModuleProbe", task.hash_table, HTT_MODULE));
    auto *result = reinterpret_cast<CHashExport *>(
        HashFind("HostModuleResult", task.hash_table, HTT_EXPORT_SYS_SYM));
    auto *anchor = reinterpret_cast<CHashExport *>(
        HashFind("HostModuleAnchor", task.hash_table, HTT_EXPORT_SYS_SYM));
    if (!module || !result || !anchor)
      return;
    s.header = module->user_data0;
    CBinFile header;
    MemCpy(&header, reinterpret_cast<const void *>(s.header), sizeof(header));
    if (header.bin_signature != BIN_SIGNATURE_VAL ||
        header.org != INVALID_PTR || header.file_size != file.size ||
        header.patch_table_offset < sizeof(header) ||
        header.patch_table_offset >= header.file_size)
      return;
    s.base = s.header + sizeof(header);
    s.end = s.header + header.patch_table_offset;
    s.image_end = s.header + header.file_size;
    s.result = result->val;
    s.anchor = anchor->val;
    s.checks = 32;
    auto inside = [&](uintptr_t address, size_t size) {
      return address >= s.base && address <= s.end && size <= s.end - address;
    };
    if (!inside(s.result, sizeof(s.value)) ||
        !inside(s.anchor, sizeof(s.values)))
      return;
    MemCpy(&s.value, reinterpret_cast<const void *>(s.result), sizeof(s.value));
    MemCpy(s.values, reinterpret_cast<const void *>(s.anchor),
           sizeof(s.values));
    if (s.values[0] == s.anchor)
      s.checks |= 1;
    if (inside(s.values[1], 32) && inside(s.values[2], 8) &&
        inside(s.values[3], 1))
      s.checks |= 2;
    if (s.values[2] == s.values[1] + 16)
      s.checks |= 4;
    if (s.values[4] == reinterpret_cast<uintptr_t>(char_bmp_alpha))
      s.checks |= 8;
    if (!(s.base & 63) && !(s.values[1] & 63))
      s.checks |= 16;
  };
  take(samples[0]);
  take(samples[1]);
  const auto &first = samples[0], &second = samples[1];
  uint64_t pair = 0;
  if ((first.checks & 1) && (second.checks & 1)) {
    if (first.image_end <= second.header || second.image_end <= first.header)
      pair |= 1;
    bool distinct = first.result != second.result;
    bool offsets = first.result - first.base == second.result - second.base;
    bool retained =
        *reinterpret_cast<volatile uint64_t *>(first.result) == first.value;
    for (unsigned i = 0; i < 5; i++) {
      if (i < 4) {
        distinct = distinct && first.values[i] != second.values[i];
        offsets = offsets && first.values[i] - first.base ==
                                 second.values[i] - second.base;
      }
      retained = retained && reinterpret_cast<volatile uint64_t *>(
                                 first.anchor)[i] == first.values[i];
    }
    if (distinct)
      pair |= 2;
    if (offsets)
      pair |= 4;
    if (first.values[4] == second.values[4])
      pair |= 8;
    if (retained)
      pair |= 16;
  }
  uint64_t args[]{first.value, second.value, first.checks, second.checks, pair};
  char text[192];
  SerialPutS(StrPrintJoin(text,
                          "HM results %016X %016X\r\nHM local %016X "
                          "%016X\r\nHM pair %016X\r\nHM DONE\r\n",
                          5, args));
}

static void BootNativeImportReport(const CDrv &dv, CTask &task)
{
  CRedSeaDirEntry file;
  if (!RedSeaFileFind(dv, dv.root_clus, "NativeImportProbe.BIN", false, file))
    return;
  auto address = [&](const char *name) {
    auto *entry = reinterpret_cast<CHashExport *>(
        HashFind(name, task.hash_table, HTT_EXPORT_SYS_SYM));
    return entry ? entry->val : 0;
  };
  const auto public_put = address("PutS");
  const auto native_put = address("__unholyos_sysv.PutS");
  const auto native_cmp = address("__unholyos_sysv.StrCmpCpp");
  uint64_t value = 0, checks = 0;
  SerialPutS("NI START\r\n");
  if (Load(dv, "/NativeImportProbe.BIN", task, LDF_SILENT)) {
    const auto result = address("NativeImportResult");
    const auto pointers = address("NativeImportBindings");
    if (result && pointers) {
      uint64_t bindings[3];
      MemCpy(&value, reinterpret_cast<const void *>(result), sizeof(value));
      MemCpy(bindings, reinterpret_cast<const void *>(pointers),
             sizeof(bindings));
      if (native_put == reinterpret_cast<uintptr_t>(PutS) &&
          bindings[0] == native_put && native_put != public_put)
        checks |= 1;
      if (native_cmp == reinterpret_cast<uintptr_t>(StrCmpCpp) &&
          bindings[1] == native_cmp)
        checks |= 2;
      if (public_put && bindings[2] == public_put &&
          address("PutS") == public_put)
        checks |= 4;
    }
  }
  uint64_t args[]{value, checks};
  char text[96];
  SerialPutS(StrPrintJoin(
      text, "NI result %016X\r\nNI bindings %016X\r\nNI DONE\r\n", 2, args));
}

static void BootATAByteReport(CDrv &dv)
{
  if (dv.fs_type!=FSt_FAT32 || dv.drv_offset!=2048 || dv.size!=132130)
    return;
  uint64_t pos=(dv.drv_offset+dv.size-131)*BLK_SIZE;
  uint8_t before[BLK_SIZE*2], after[BLK_SIZE*2];
  constexpr uint8_t patch[]{1,2,3,4,5,6,7};
  constexpr size_t offset=BLK_SIZE-3;
  auto &bd=*dv.bd;
  auto flags=bd.flags;
  bool okay=BlkDevReadBytes(bd,before,pos,sizeof(before));
  if (okay) {
    bd.flags|=BDF_READ_ONLY_OVERRIDE;
    okay=BlkDevWriteBytes(bd,patch,pos+offset,sizeof(patch)) &&
         BlkDevReadBytes(bd,after,pos,sizeof(after));
    for (size_t i=0;okay && i<sizeof(after);i++)
      okay=after[i]==(i>=offset && i<offset+sizeof(patch)?patch[i-offset]:before[i]);
    bool restored=BlkDevWriteBytes(bd,before+offset,pos+offset,sizeof(patch)) &&
                  BlkDevReadBytes(bd,after,pos,sizeof(after));
    for (size_t i=0;restored && i<sizeof(after);i++)
      restored=after[i]==before[i];
    okay=okay && restored;
  }
  bd.flags=flags;
  SerialPutS("UnholyOS: ATA partial sectors ");
  SerialPutHex(okay);
  SerialPutS("\r\n");
}

template <typename T> static bool BootFifoCheck(const CFifo<T> *f, size_t size)
{
  return reinterpret_cast<uintptr_t>(f) >= MEM_HEAP_BASE &&
         MSize(f) >= sizeof(*f) &&
         reinterpret_cast<uintptr_t>(f->buf) >= MEM_HEAP_BASE &&
         MSize(f->buf) >= size * sizeof(T) && f->mask == int64_t(size - 1);
}

void BootPreCompilerProbe()
{
  SerialPutS("UnholyOS: PS/2 heap FIFOs ");
  SerialPutHex(BootFifoCheck(kbd.fifo, 8) &&
               BootFifoCheck(kbd.fifo2, 0x1000) &&
               BootFifoCheck(kbd.scan_code_fifo, 0x1000) &&
               BootFifoCheck(ms_hard.fifo, 8) &&
               BootFifoCheck(ms_hard.fifo2, 0x1000));
  SerialPutS("\r\n");
  SerialPutS("UnholyOS: DVD LBA ");
  SerialPutHex(SYS_BOOT_BLK);
  SerialPutS(", source ");
  SerialPutHex(SYS_BOOT_SRC & 0xFFFF);
  SerialPutS(", shift ");
  SerialPutHex(SYS_BOOT_SRC >> 16);
  SerialPutS(", E820 entries ");
  SerialPutHex(SYS_E820_COUNT);
  SerialPutS(", physical space ");
  SerialPutHex(MEM_PHYSICAL_SPACE);
  SerialPutS(", mapped space ");
  SerialPutHex(MEM_MAPPED_SPACE);
  SerialPutS(", PML4 ");
  SerialPutHex(MEM_PML4);
  SerialPutS(", heap base ");
  SerialPutHex(MEM_HEAP_BASE);
  SerialPutS(", run level ");
  SerialPutHex(SYS_RUN_LEVEL);
  SerialPutS(", heap limit ");
  SerialPutHex(MEM_HEAP_LIMIT);
  SerialPutS(", data pool ");
  SerialPutHex(reinterpret_cast<uintptr_t>(SYS_DATA_BP));
  SerialPutS(", uncached alias ");
  SerialPutHex(dev.uncached_alias);
  SerialPutS(", device ranges ");
  SerialPutHex(reinterpret_cast<uintptr_t>(&dev.mem32_head));
  SerialPutS(", cache line ");
  SerialPutHex(sys_cache_line_width);
  SerialPutS(", focus ");
  SerialPutHex(reinterpret_cast<uintptr_t>(sys_focus_task));
  SerialPutS(", macro queue ");
  SerialPutHex(reinterpret_cast<uintptr_t>(&sys_macro_head));
  SerialPutS(", reverse bits ");
  SerialPutHex(reinterpret_cast<uintptr_t>(rev_bits_table));
  SerialPutS(", set bits ");
  SerialPutHex(reinterpret_cast<uintptr_t>(set_bits_table));
  SerialPutS(", ext slots ");
  SerialPutHex(reinterpret_cast<uintptr_t>(ext));
  SerialPutS(", pow10 ");
  SerialPutHex(reinterpret_cast<uintptr_t>(pow10_I64));
  SerialPutS(", IDT ");
  SerialPutHex(reinterpret_cast<uintptr_t>(dev.idt));
  SerialPutS(", counters ");
  SerialPutHex(reinterpret_cast<uintptr_t>(&cnts));
  SerialPutS(", timer read ");
  SerialPutHex(SysTimerRead());
  SerialPutS(", PCI directory ");
  SerialPutHex(SYS_PCIBIOS_SERVICE_DIR);
  SerialPutS(", PCI service ");
  SerialPutHex(SYS_PCI_SERVICES);
  SerialPutS(", PCI host ");
  SerialPutHex(PCIReadU32(0, 0, 0, 0));
  SerialPutS(", HPET read ");
  SerialPutHex(cnts.HPET_freq ? HPET() : 0);
  SerialPutS(", raw screen ");
  SerialPutHex(reinterpret_cast<uintptr_t>(text.raw_scrn_image));
  SerialPutS(", compiler imports ");
  SerialPutHex(reinterpret_cast<uintptr_t>(&compiler_imports));
  SerialPutS("\r\n");
  if (adam_task->cur_dv)
    BootDVDReport(*adam_task->cur_dv);
  else
    SerialPutS("UnholyOS: Could not mount the boot DVD\r\n");
}

static bool BootCfgBytes(const uint8_t *p,size_t bytes,uint8_t value)
{
  for (size_t i=0;i<bytes;i++)
    if (p[i]!=value)
      return false;
  return true;
}

static bool BootCfgPool(const CBlkPool *bp,bool low)
{
  if (!bp)
    return false;
  for (auto *blk=bp->mem_free_lst;blk;blk=blk->next) {
    auto addr=reinterpret_cast<uintptr_t>(blk);
    size_t size=uint64_t(blk->pags)<<MEM_PAG_BITS;
    if ((addr<0x1000000)!=low || size<128)
      continue;
    auto *p=reinterpret_cast<const uint8_t *>(blk);
    return BootCfgBytes(p+sizeof(CMemBlk),64,sys_mem_init_val) &&
           BootCfgBytes(p+size-32,32,sys_mem_init_val);
  }
  return false;
}

void BootKernelCfgReport()
{
  auto *dvd=adam_task->cur_dv;
  CRedSeaDirEntry entry;
  size_t prefix;
  if (!dvd || !RedSeaFileLookup(*dvd,"/KernelCfgProbe.HC",false,false,entry,prefix))
    return;

  bool boot=dvd==MountedDrive(kcfg_boot_drv_let) &&
            Let2DrvCpp(':',false)==dvd && blkdev.boot_drv_let==kcfg_boot_drv_let &&
            blkdev.first_hd_drv_let==kcfg_first_hd_drv_let;
  auto *home=DirNameAbs("~",*adam_task);
  auto *idle=CurrentCPU()->idle_task;
  bool home_ok=home && idle && blkdev.home_dir &&
      home[0]==KCfgHomeDrive(kcfg_home_dir,kcfg_boot_drv_let) &&
      !StrCmpCpp(reinterpret_cast<uint8_t *>(home+1),
                 reinterpret_cast<const uint8_t *>(kcfg_home_dir+1)) &&
      !StrCmpCpp(reinterpret_cast<uint8_t *>(home),
                 reinterpret_cast<uint8_t *>(blkdev.home_dir)) &&
      idle->cur_dv==MountedDrive(home[0]) &&
      !StrCmpCpp(reinterpret_cast<uint8_t *>(idle->cur_dir),
                 reinterpret_cast<uint8_t *>(home+2));
  Free(home);
  auto *bp=SYS_DATA_BP?SYS_DATA_BP:SYS_CODE_BP;
  auto cache_request=KCfgScale2Mem(bp->alloced_u8s,kcfg_cache_min,kcfg_cache_max,
                                  kcfg_cache_limit);
  bool cache=cache_request<0x2000?!blkdev.cache_base:
      blkdev.cache_base && MSize(blkdev.cache_base)>=cache_request &&
      uint64_t(blkdev.cache_size)==MSize(blkdev.cache_base)/sizeof(CCacheBlk)*BLK_SIZE;
  bool heap=true;
  auto *hc=adam_task->data_heap;
  const size_t sizes[]{37,4097};
  for (size_t size:sizes) {
    auto *p=MAlloc(size,hc);
    heap &= p && (!(sys_heap_init_flag&1) ||
                  BootCfgBytes(p,MSize(p),sys_heap_init_val));
    if (p) {
      MemSet(p,sys_heap_init_val^0xFF,MSize(p));
      Free(p);
    }
    p=CAlloc(size,hc);
    heap &= p && BootCfgBytes(p,size,0) &&
           (!(sys_heap_init_flag&1) || BootCfgBytes(p+size,MSize(p)-size,
                                                    sys_heap_init_val));
    Free(p);
  }
  bool low=!sys_mem_init_flag || BootCfgPool(SYS_CODE_BP,true);
  bool high=!sys_mem_init_flag || BootCfgPool(SYS_CODE_BP,false);
  bool data=!sys_mem_init_flag || !SYS_DATA_BP || BootCfgPool(SYS_DATA_BP,false);
  auto run=ExeFile("/KernelCfgProbe.HC");
  auto var=ExePutS("kcfg_probe_vars[0]+256*kcfg_probe_vars[1]+"
                   "65536*kcfg_probe_vars[2]+16777216*kcfg_probe_vars[3];",
                   nullptr,0);
  bool vars=run.okay && run.value==0x04030201 && var.okay &&
            (!sys_var_init_flag || var.value==uint64_t(sys_var_init_val)*0x01010101);

  SerialPutS("UnholyOS: kernel cfg checks ");
  SerialPutHex(boot | (home_ok<<1) | (cache<<2) | (heap<<3) |
               (low<<4) | (high<<5) | (data<<6) | (vars<<7));
  SerialPutS(", VGA "); SerialPutHex(bool(SYS_RUN_LEVEL&RLF_VGA));
  SerialPutS(", rows "); SerialPutHex(text.rows);
  SerialPutS(", mem flag/value "); SerialPutHex(sys_mem_init_flag);
  SerialPutS("/"); SerialPutHex(sys_mem_init_val);
  SerialPutS(", heap flag/value "); SerialPutHex(sys_heap_init_flag);
  SerialPutS("/"); SerialPutHex(sys_heap_init_val);
  SerialPutS(", var flag/value "); SerialPutHex(sys_var_init_flag);
  SerialPutS("/"); SerialPutHex(sys_var_init_val);
  SerialPutS(", var bytes "); SerialPutHex(var.value);
  SerialPutS(", boot "); SerialPutHex(blkdev.boot_drv_let);
  SerialPutS(", HD "); SerialPutHex(blkdev.first_hd_drv_let);
  SerialPutS(", mounted HD "); SerialPutHex(bool(MountedDrive(kcfg_first_hd_drv_let)));
  SerialPutS(", home "); SerialPutS(blkdev.home_dir);
  SerialPutS(", cache request "); SerialPutHex(cache_request);
  SerialPutS(", cache bytes "); SerialPutHex(blkdev.cache_size);
  SerialPutS("\r\n");
}

extern "C" void BootProbePutKeyHC(),BootProbePutSHC();
extern "C" void KeyDevRemCpp(CKeyDevEntry *entry);

extern "C" bool BootProbePutSCpp(const char *str)
{
  if (CurrentTask()!=adam_task || !IsRawCpp())
    return false;
  SerialPutS(str);
  return true;
}

extern "C" bool BootProbePutKeyCpp(int64_t ch,int64_t)
{
  const char str[]{static_cast<char>(ch),0};
  return BootProbePutSCpp(str);
}

void BootProbe()
{
  SerialPutS("UnholyOS: text base ");
  SerialPutHex(reinterpret_cast<uintptr_t>(gr.text_base));
  SerialPutS(", compiler run level ");
  SerialPutHex(SYS_RUN_LEVEL);
  SerialPutS("\r\n");
  if (adam_task->cur_dv) {
    // Keep fixture traces from overwriting the frames inspected by TestBoot.
    auto *trace=KeyDevAddCpp(reinterpret_cast<uintptr_t>(BootProbePutKeyHC),
                            reinterpret_cast<uintptr_t>(BootProbePutSHC),
                            0x50000000,false);
    BootFileProgramReport(*adam_task->cur_dv, "/DriveServicesProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/PathNamesProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/DirectoryServicesProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/ClusterEntryProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/DiskCacheProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/StorageLifecycleProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/StorageLifecycleNativeProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/FileBackedRedSeaProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/FileBackedRedSeaWriteProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/FileBackedRedSeaNativeProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/NestedRedSeaProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/RedSeaFreeListProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/RedSeaISOImageProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/NestedRedSeaNativeProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/OpticalImageProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/ListUtilitiesProbe.HC");
    CRedSeaDirEntry optimizer_entry;
    size_t optimizer_prefix;
    if (RedSeaFileLookup(*adam_task->cur_dv, "/OptimizerAOTProbe.HC", false,
                         false, optimizer_entry, optimizer_prefix))
      BootFileProgramReport(*adam_task->cur_dv, "/OptimizerAOTProbe.HC");
    else
      BootFileProgramReport(*adam_task->cur_dv, "/OptimizerProbe.HC");
    if (RedSeaFileLookup(*adam_task->cur_dv, "/RegisterAllocationAOTProbe.HC",
                         false, false, optimizer_entry, optimizer_prefix))
      BootFileProgramReport(*adam_task->cur_dv, "/RegisterAllocationAOTProbe.HC");
    else {
      BootFileProgramReport(*adam_task->cur_dv, "/RegisterAllocationProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv, "/RegisterAllocationNativeProbe.HC");
    }
    if (RedSeaFileLookup(*adam_task->cur_dv, "/AddressFoldAOTProbe.HC",
                         false, false, optimizer_entry, optimizer_prefix))
      BootFileProgramReport(*adam_task->cur_dv, "/AddressFoldAOTProbe.HC");
    else {
      BootFileProgramReport(*adam_task->cur_dv, "/AddressFoldProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv, "/AddressFoldNativeProbe.HC");
    }
    if (RedSeaFileLookup(*adam_task->cur_dv,"/BackendAOTProbe.HC",
                         false,false,optimizer_entry,optimizer_prefix)) {
      BootFileProgramReport(*adam_task->cur_dv,"/BackendAOTProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/DivFaultAOTProbe.HC");
    } else {
      BootFileProgramReport(*adam_task->cur_dv,"/BackendProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/BackendNativeProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/DivFaultProbe.HC");
    }
    if (RedSeaFileLookup(*adam_task->cur_dv,"/AdamMathAOTProbe.HC",
                         false,false,optimizer_entry,optimizer_prefix))
      BootFileProgramReport(*adam_task->cur_dv,"/AdamMathAOTProbe.HC");
    else
      BootFileProgramReport(*adam_task->cur_dv,"/AdamMathProbe.HC");
    if (RedSeaFileLookup(*adam_task->cur_dv,"/AdamMemAOTProbe.HC",
                         false,false,optimizer_entry,optimizer_prefix))
      BootFileProgramReport(*adam_task->cur_dv,"/AdamMemAOTProbe.HC");
    else
      BootFileProgramReport(*adam_task->cur_dv,"/AdamMemProbe.HC");
    if (RedSeaFileLookup(*adam_task->cur_dv,"/AdamTaskAOTProbe.HC",
                         false,false,optimizer_entry,optimizer_prefix))
      BootFileProgramReport(*adam_task->cur_dv,"/AdamTaskAOTProbe.HC");
    else
      BootFileProgramReport(*adam_task->cur_dv,"/AdamTaskProbe.HC");
    if (RedSeaFileLookup(*adam_task->cur_dv,"/UAsmAOTProbe.HC",
                         false,false,optimizer_entry,optimizer_prefix))
      BootFileProgramReport(*adam_task->cur_dv,"/UAsmAOTProbe.HC");
    else {
      BootFileProgramReport(*adam_task->cur_dv,"/UAsmProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/UAsmNativeProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/UAsmOrderProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/UAsmListingProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/UAsmOperandProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/FunRepProbe.HC");
    }
    BootFileProgramReport(*adam_task->cur_dv, "/ColorConversionsProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/FormatMissingArgsProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/SystemDefinesProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/CompilerDefinesProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/StringDefinesProbe.HC");
    BootLateImportReport(*adam_task->cur_dv, *adam_task);
    BootHostModuleReport(*adam_task->cur_dv, *adam_task);
    BootNativeImportReport(*adam_task->cur_dv, *adam_task);
    if (MountedDrive('C')) {
      BootFileProgramReport(*adam_task->cur_dv,"/Fat32ReadProbe.HC");
      if (BootFileProgramReport(*adam_task->cur_dv,"/AtaWriteProbe.HC").okay)
        BootATAByteReport(*MountedDrive('C'));
      BootFileProgramReport(*adam_task->cur_dv,"/AtaWriteRejectProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/AtaRecoveryProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/Fat32WriteProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/Fat32FormatProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/Fat32StreamProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/Fat32TreeProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/Fat32ClusterProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/FatSectorCacheProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/FatSectorCacheNativeProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv,"/Fat32ImageProbe.HC");
    }
    BootFileProgramReport(*adam_task->cur_dv,"/Fat32RejectProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/ArcProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/SplineProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/FloodFillProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/SpriteFloodProbe.HC");
    BootStartupReport(*adam_task->cur_dv);
    BootLexReport(*adam_task->cur_dv);
    BootDirectiveReport(*adam_task->cur_dv);
    BootDocLexReport(*adam_task->cur_dv);
    BootExpressionReport(*adam_task->cur_dv);
    BootFunctionReport(*adam_task->cur_dv);
    BootFileProgramReport(*adam_task->cur_dv, "/Print.HC");
    BootPrintReport(*adam_task->cur_dv, "/PrintSourceProbe.HC");
    BootStreamReport(*adam_task->cur_dv);
    BootMemoryReport(*adam_task->cur_dv);
    BootFileProgramReport(*adam_task->cur_dv, "/SubIntAccess.HC");
    BootAggregateReport(*adam_task->cur_dv);
    BootCompoundReport(*adam_task->cur_dv);
    BootModuleReport(*adam_task->cur_dv, *adam_task);
    BootProbeReport(*adam_task->cur_dv, *adam_task, "/RuntimeProbe.BIN",
                    "RuntimeProbeResult", "UnholyOS: runtime probe ");
    BootProbeReport(*adam_task->cur_dv, *adam_task, "/FileReadProbe.BIN",
                    "FileReadProbeResult", "UnholyOS: file probe ");
    BootProbeReport(*adam_task->cur_dv, *adam_task, "/ExceptProbe.BIN",
                    "ExceptProbeResult", "UnholyOS: exception probe ");
    BootProbeReport(*adam_task->cur_dv, *adam_task, "/FormatProbe.BIN",
                    "FormatProbeResult", "UnholyOS: format probe ");
    auto *hash_caller =
        Load(*adam_task->cur_dv, "/HashCaller.BIN", *adam_task, LDF_JUST_LOAD);
    if (hash_caller &&
        BootPendingImport(*adam_task, "/HashCaller", "HashTargetFn") &&
        BootPendingImport(*adam_task, "/HashCaller", "HashTargetVar")) {
      BootProbeReport(*adam_task->cur_dv, *adam_task, "/HashProbe.BIN",
                      "HashProbeResult", "UnholyOS: hash probe ");
      if (!HashSingleTableFind("HashTargetFn", adam_task->hash_table,
                               HTT_IMPORT_SYS_SYM) &&
          !HashSingleTableFind("HashTargetVar", adam_task->hash_table,
                               HTT_IMPORT_SYS_SYM) &&
          LoadPass2(*hash_caller))
        SerialPutS("UnholyOS: typed imports resolved\r\n");
    }
    BootProbeReport(*adam_task->cur_dv, *adam_task, "/DocProbe.BIN",
                    "DocProbeResult", "UnholyOS: document probe ");
    BootProbeReport(*adam_task->cur_dv, *adam_task, "/CompilerRuntimeProbe.BIN",
                    "CompilerRuntimeProbeResult",
                    "UnholyOS: compiler runtime probe ");
    BootProbeReport(*adam_task->cur_dv, *adam_task, "/FileWriteProbe.BIN",
                    "FileWriteProbeResult", "UnholyOS: write probe ");
    BootVariadicReport(
        *adam_task->cur_dv, *adam_task, "/InternalTypesProbe.HC",
        "/InternalTypesProbe.BIN.Z",
        "Cmp(\"::/InternalTypesProbe.HC\",,\"B:/InternalTypesProbe.BIN.Z\");");
    BootVariadicReport(
        *adam_task->cur_dv, *adam_task, "/FunctionRecordsProbe.HC",
        "/FunctionRecordsProbe.BIN.Z",
        "Cmp(\"::/FunctionRecordsProbe.HC\",,\"B:/FunctionRecordsProbe.BIN.Z\");");
    BootStagedLoadReport(*adam_task->cur_dv, "/LoadApiProbe.HC",
                         "::/LoadApiConsumer.BIN", "B:/LoadApiConsumer.BIN",
                         "UnholyOS: Load API input bytes verified\r\n");
    BootStagedLoadReport(*adam_task->cur_dv, "/LoadPass2Probe.HC",
                         "::/LateImportConsumer.BIN",
                         "B:/LateImportConsumer.BIN",
                         "UnholyOS: LoadPass2 input bytes verified\r\n");
    BootVariadicReport(
        *adam_task->cur_dv, *adam_task, "/AssertWarningProbe.HC",
        "/AssertWarningProbe.BIN.Z",
        "Cmp(\"::/AssertWarningProbe.HC\",,\"B:/AssertWarningProbe.BIN.Z\");");
    BootFileProgramReport(*adam_task->cur_dv, "/MemberMetaProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/MemSetProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/ClassMeta.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/ClassReportProbe.HC");
    BootClassRecordsReport(*adam_task->cur_dv);
    BootVariadicReport(*adam_task->cur_dv, *adam_task, "/LastClassProbe.HC",
                       "/LastClassProbe.BIN.Z",
                       "Cmp(\"::/LastClassProbe.HC\",,\"B:/LastClassProbe.BIN.Z\");");
    BootCmpReport(*adam_task->cur_dv, *adam_task);
    BootImportReport(*adam_task->cur_dv, *adam_task);
    BootAsmReport(*adam_task->cur_dv, *adam_task);
    BootAsmBranchReport(*adam_task->cur_dv, *adam_task);
    BootAsmListingReport(*adam_task->cur_dv, *adam_task);
    BootSchedulerReport(*adam_task->cur_dv);
    BootJobReport(*adam_task->cur_dv);
    BootKeyboardReport(*adam_task->cur_dv);
    BootFileProgramReport(*adam_task->cur_dv, "/MouseProbe.HC");
    if (BootFileProgramReport(*adam_task->cur_dv, "/DCProbe.HC").okay)
      if (auto *ram = MountedDrive('B'))
        BootGuestFileReport(*ram, "/DCProbe.GR.Z");
    BootFileProgramReport(*adam_task->cur_dv, "/BitmapDiffProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/CaptureProbe.HC");
    BootRasterReport(*adam_task->cur_dv);
    BootFileProgramReport(*adam_task->cur_dv, "/CursorProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/CursorExcept.HC");
    BootFunctionPtrReport(*adam_task->cur_dv, *adam_task);
    BootVariadicReport(*adam_task->cur_dv, *adam_task, "/VariadicProbe.HC",
                       "/VariadicProbe.BIN.Z",
                       "Cmp(\"::/VariadicProbe.HC\",,\"B:/VariadicProbe.BIN.Z\");");
    BootVariadicReport(*adam_task->cur_dv, *adam_task, "/VariadicPtrProbe.HC",
                       "/VariadicPtrProbe.BIN.Z",
                       "Cmp(\"::/VariadicPtrProbe.HC\",,\"B:/VariadicPtrProbe.BIN.Z\");");
    BootGridReport(*adam_task->cur_dv);
    BootFileProgramReport(*adam_task->cur_dv, "/DocFrame.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/DocButton.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/DirectoryProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/DirContextProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/FileStreamProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/FileCopyProbe.HC");
    BootVariadicReport(*adam_task->cur_dv, *adam_task, "/Doc/QueueProbe.HC",
                       "/QueueProbe.BIN.Z",
                       "Cmp(\"::/Doc/QueueProbe.HC\",,\"B:/QueueProbe.BIN.Z\");");
    BootVariadicReport(*adam_task->cur_dv, *adam_task, "/MathHelpersProbe.HC",
                       "/MathHelpersProbe.BIN.Z",
                       "Cmp(\"::/MathHelpersProbe.HC\",,\"B:/MathHelpersProbe.BIN.Z\");");
    BootVariadicReport(*adam_task->cur_dv, *adam_task, "/MusicPrecision.HC",
                       "/MusicPrecision.BIN.Z",
                       "Cmp(\"::/MusicPrecision.HC\",,\"B:/MusicPrecision.BIN.Z\");");
    BootVariadicReport(*adam_task->cur_dv, *adam_task, "/WaveformProbe.HC",
                       "/WaveformProbe.BIN.Z",
                       "Cmp(\"::/WaveformProbe.HC\",,\"B:/WaveformProbe.BIN.Z\");");
    BootVariadicReport(*adam_task->cur_dv, *adam_task, "/SoundEffectsProbe.HC",
                       "/SoundEffectsProbe.BIN.Z",
                       "Cmp(\"::/SoundEffectsProbe.HC\",,\"B:/SoundEffectsProbe.BIN.Z\");");
    BootVariadicReport(*adam_task->cur_dv, *adam_task, "/FramePtrProbe.HC",
                       "/FramePtrProbe.BIN.Z",
                       "Cmp(\"::/FramePtrProbe.HC\",,\"B:/FramePtrProbe.BIN.Z\");");
    BootVariadicReport(
        *adam_task->cur_dv, *adam_task, "/StrScanProbe.HC",
        "/StrScanProbe.BIN.Z",
        "Cmp(\"::/StrScanProbe.HC\",,\"B:/StrScanProbe.BIN.Z\");");
    BootVariadicReport(
        *adam_task->cur_dv, *adam_task, "/DocScanProbe.HC",
        "/DocScanProbe.BIN.Z",
        "Cmp(\"::/DocScanProbe.HC\",,\"B:/DocScanProbe.BIN.Z\");");
    BootVariadicReport(*adam_task->cur_dv, *adam_task,
                       "/StringUtilitiesProbe.HC",
                       "/StringUtilitiesProbe.BIN.Z",
                       "Cmp(\"::/StringUtilitiesProbe.HC\",,\"B:/"
                       "StringUtilitiesProbe.BIN.Z\");");
    BootVariadicReport(
        *adam_task->cur_dv, *adam_task, "/StrPrintFlagsProbe.HC",
        "/StrPrintFlagsProbe.BIN.Z",
        "Cmp(\"::/StrPrintFlagsProbe.HC\",,\"B:/StrPrintFlagsProbe.BIN.Z\");");
    BootVariadicReport(
        *adam_task->cur_dv, *adam_task, "/FloatScanProbe.HC",
        "/FloatScanProbe.BIN.Z",
        "Cmp(\"::/FloatScanProbe.HC\",,\"B:/FloatScanProbe.BIN.Z\");");
    BootVariadicReport(
        *adam_task->cur_dv, *adam_task, "/DateScanProbe.HC",
        "/DateScanProbe.BIN.Z",
        "Cmp(\"::/DateScanProbe.HC\",,\"B:/DateScanProbe.BIN.Z\");");
    BootVariadicReport(
        *adam_task->cur_dv, *adam_task, "/StringCompareProbe.HC",
        "/StringCompareProbe.BIN.Z",
        "Cmp(\"::/StringCompareProbe.HC\",,\"B:/StringCompareProbe.BIN.Z\");");
    if (BootFileProgramReport(*adam_task->cur_dv, "/FifoProbe.HC").okay) {
      auto *fun = reinterpret_cast<CHashFun *>(
          HashFind("FifoProbe", adam_task->hash_table, HTT_FUN));
      auto *heap = adam_task->data_heap;
      const auto used = heap->used_u8s;
      uint64_t result = 0;
      bool okay = fun && CallHolyC0Checked(
          reinterpret_cast<const uint8_t *>(fun->exe_addr), &result) &&
          result == 0x1FF && heap->used_u8s == used;
      SerialPutS("UnholyOS: FIFO heap cleanup ");
      SerialPutHex(okay);
      SerialPutS("\r\n");
    }
    BootTimeClockReport(*adam_task->cur_dv);
    BootFileProgramReport(*adam_task->cur_dv, "/FileOperationsProbe.HC");
    {
      auto run_level = SYS_RUN_LEVEL;
      SYS_RUN_LEVEL |= RLF_DOC;
      BootFileProgramReport(*adam_task->cur_dv, "/DocBinLinkProbe.HC");
      BootFileProgramReport(*adam_task->cur_dv, "/SpriteProbe.HC");
      SYS_RUN_LEVEL = run_level;
    }
    if (BootFileProgramReport(*adam_task->cur_dv, "/DocCallback.HC").okay) {
      auto thrown = ExePutS("DocCBThrowTest;", nullptr, 0);
      auto cleanup = ExePutS("DocCBThrowCheck;", nullptr, 0);
      SerialPutS("UnholyOS: document callback propagation ");
      SerialPutHex(!thrown.okay && thrown.exception == 0x4243636F44 &&
                   cleanup.okay && cleanup.value == 1);
      SerialPutS("\r\n");
    }
    BootTryReport(*adam_task->cur_dv, *adam_task);
    BootFileProgramReport(*adam_task->cur_dv, "/Exceptions.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/ScreenProbe.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/PaletteProbe.HC");
    if (BootFileProgramReport(*adam_task->cur_dv,"/FontTextProbe.HC").okay) {
      auto glyph=text.font[255];
      BootFileProgramReport(*adam_task->cur_dv,"/Demo/ExtChars.HC");
      SerialPutS("UnholyOS: extended character glyph ");
      SerialPutHex(text.font[255]);
      SerialPutS("\r\n");
      text.font[255]=glyph;
    }
    BootSoundReport(*adam_task->cur_dv, *adam_task);
    BootFileProgramReport(*adam_task->cur_dv, "/DateOffsetProbe.HC");
    if (BootFileProgramReport(*adam_task->cur_dv,"/PromptProbe.HC").okay)
      BootFileProgramReport(*adam_task->cur_dv,"/Demo/Prompt.HC");
    BootFileProgramReport(*adam_task->cur_dv, "/AsmListingScope.HC");
    BootFixedAsmReport(*adam_task->cur_dv, *adam_task);
    BootSwitchReport(*adam_task->cur_dv, *adam_task);
    BootISOReport(*adam_task->cur_dv);
    if (trace)
      KeyDevRemCpp(trace);
  }
}
