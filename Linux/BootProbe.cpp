#include <initializer_list>
#include "BootProbe.hpp"
#include "../Kernel/KernelB.UHPP"
#include "../Kernel/KExts.UHPP"
#include "../Adam/Gr/GrGlbls.UHPP"
#include "../Adam/Gr/GrExt.UHPP"
#include "../Adam/DolDoc/DolDoc.UHPP"
#include "../Adam/MakeAdam.UHPP"
#include "../Compiler/CompilerA.UHPP"

[[gnu::noinline]] void BootHexField(const char *label, uint64_t value)
{
  SerialPutS(label);
  SerialPutHex(value);
}

[[gnu::noinline]] static void BootHexReport(const char *label,uint64_t value)
{
  BootSerialReport(label);
  SerialPutHex(value);
}

void BootHexLast(const char *label,uint64_t value)
{
  BootHexField(label,value);
  SerialPutS("\r\n");
}

[[gnu::noinline]] static void BootHexLine(const char *label,uint64_t value)
{
  SerialPutS("UnholyOS: ");
  BootHexLast(label,value);
}

static constexpr uint64_t BootFileHash(uint64_t hash, const uint8_t *buf, size_t bytes)
{
  for (size_t i = 0; i < bytes; i++)
    hash = (hash ^ buf[i]) * 1099511628211ULL;
  return hash;
}

// Keep the compiler test inputs on the test DVD. The kernel and the
// packer use the same field order and include each terminating zero.
static struct CProbeSources {
#define PROBE_SOURCE(name,text) char name[sizeof(text)];
#include "Fixtures/ProbeSources.inc"
#undef PROBE_SOURCE
} inputs;

static consteval uint64_t BootSourcesHash()
{
  constexpr uint8_t text[]=
#define PROBE_SOURCE(name,text) text "\0"
#include "Fixtures/ProbeSources.inc"
#undef PROBE_SOURCE
  ;
  static_assert(sizeof(text)==sizeof(inputs)+1);
  return BootFileHash(14695981039346656037ULL,text,sizeof(inputs));
}

static bool BootSourcesRead(const CDrv &dv)
{
  size_t size;
  auto *src=FileRead(dv,"/Linux/ProbeSources.BIN",size,adam_task->data_heap);
  const bool valid=src && size==sizeof(inputs) &&
      BootFileHash(14695981039346656037ULL,src,size)==BootSourcesHash();
  if (valid)
    MemCpy(&inputs,src,size);
  else
    BootSerialReport("Missing or invalid compiler probe inputs\r\n");
  Free(src);
  return valid;
}

[[gnu::noinline]] static size_t BootHolyCPath(char *path,const char *stem)
{
  const auto len=StrLen(stem);
  if (len>STR_LEN-5) {
    *path=0;
    return len+1;
  }
  path[0]='/';
  MemCpy(path+1,stem,len);
  __builtin_memcpy(path+len+1,".HC",4);
  return len+1;
}

// Keep one CExeResult on the stack for probes that only check success.
[[gnu::noinline]] static bool BootFileOkay(const CDrv &dv,const char *path)
{
  return BootFileProgramReport(dv,path).okay;
}

static CExeResult BootIndexed(const char *src);

static const char *BootFileProgramsReport(const CDrv &dv,const char *stems)
{
  char source[STR_LEN];
  while (*stems) {
    // These tests inspect the indexed emitter's own bytes and register masks.
    constexpr char prefix[]="indexed ";
    bool indexed=!StrNCmpCpp(stems,prefix,sizeof(prefix)-1);
    if (indexed)
      stems+=sizeof(prefix)-1;
    stems+=BootHolyCPath(source,stems);
    if (!*source)
      continue;
    if (indexed) {
      size_t size;
      auto *src=FileRead(dv,source,size,adam_task->data_heap);
      if (src) {
        BootProgramStart(source);
        auto run=BootIndexed(reinterpret_cast<const char *>(src));
        BootProgramFinish(source,run.okay);
        Free(src);
      }
    } else
      BootFileProgramReport(dv,source);
  }
  return stems;
}

static char *BootProbeListRead(const CDrv &dv,const char *path,size_t &size)
{
  auto *list=reinterpret_cast<char *>(FileRead(dv,path,size,adam_task->data_heap));
  if (list) {
    auto *dst=list;
    for (auto *p=list;p<list+size;p++)
      if (*p!='\r')
        *dst++=*p=='\n'?0:*p;
    *dst=0;
    size=dst-list;
  }
  return list;
}

static void BootProbeGroup(const CDrv &dv,const char *&group,const char *end)
{
  if (group && group<end)
    group=BootFileProgramsReport(dv,group)+1;
}

static void BootAOTProgramsReport(const CDrv &dv)
{
  size_t size;
  auto *list=BootProbeListRead(dv,inputs.path_probe_aot,size);
  if (!list)
    return;
  // Blank lines separate each compiled list and its source fallback.
  auto *end=list+size;
  for (const char *paths=list;paths<end && *paths;) {
    const char *aot=paths;
    while (paths<end && *paths)
      paths+=StrLen(paths)+1;
    if (paths>=end)
      break;
    const char *source=++paths;
    while (paths<end && *paths)
      paths+=StrLen(paths)+1;
    if (paths<end)
      paths++;
    CRedSeaDirEntry entry;
    size_t prefix;
    char path[STR_LEN];
    BootHolyCPath(path,aot);
    BootFileProgramsReport(dv,*path && RedSeaFileLookup(dv,path,false,false,entry,prefix)
        ? aot : source);
  }
  Free(list);
}

enum class CProbeRun {Source,Module,Record};

static void BootProbeList(const CDrv &dv,const char *path,CProbeRun run=CProbeRun::Source)
{
  auto &task=*adam_task;
  size_t size;
  auto *list=BootProbeListRead(dv,path,size);
  if (!list)
    return;
  auto *end=list+size;
  char source[STR_LEN];
  for (const char *p=list;p<end;) {
    if (!*p) {
      p++;
      continue;
    }
    if (run==CProbeRun::Source)
      p=BootFileProgramsReport(dv,p);
    else {
      p+=BootHolyCPath(source,p);
      if (*source)
        BootSourceModuleReport(dv,task,source,run==CProbeRun::Record);
    }
  }
  Free(list);
}

static void BootDVDReport(const CDrv &dv)
{
  CRedSeaDirEntry boot, kernel;
  if (!RedSeaFileFind(dv, dv.root_clus, "0000Boot", boot, FUF_JUST_DIRS) ||
      !RedSeaFileFind(dv, boot.clus, "0000Kernel.BIN.C", kernel, FUF_JUST_FILES)) {
    BootSerialReport("Kernel file not found on boot DVD\r\n");
    return;
  }

  uint8_t buf[4 * DVD_BLK_SIZE];
  uint64_t hash = 14695981039346656037ULL;
  for (uint64_t pos = 0; pos < kernel.size;) {
    uint64_t left = kernel.size - pos;
    size_t bytes = left < sizeof(buf) ? left : sizeof(buf);
    if (!RedSeaFileRead(dv, kernel, pos, buf, bytes)) {
      BootSerialReport("Could not read the kernel file from boot DVD\r\n");
      return;
    }
    hash = BootFileHash(hash, buf, bytes);
    pos += bytes;
  }

  BootHexReport("RedSea drive ",reinterpret_cast<uintptr_t>(&dv));
  BootHexField(", port ", dv.bd->base0);
  BootHexField(", unit ", dv.bd->unit);
  BootHexField(", root ", dv.root_clus);
  BootHexField(", kernel cluster ", kernel.clus);
  BootHexField(", size ", kernel.size);
  BootHexLast(", hash ", hash);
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
  BootHexReport("compiler module ",reinterpret_cast<uintptr_t>(&module));
  BootHexField(", image ", entry->user_data0);
  BootHexField(", size ", header.file_size);
  BootHexField(", patch table ", header.patch_table_offset);
  BootHexLast(", loaded hash ",
               BootFileHash(14695981039346656037ULL, image, header.file_size));
}

void BootOpcodeResourceReport(const CDrv &dvd)
{
  CRedSeaDirEntry probe;
  if (!RedSeaFileFind(dvd, dvd.root_clus, "OpcodeProbe.HC", probe, FUF_JUST_FILES))
    return;
  uint8_t letter = 'Z';
  while (letter >= 'A' && (letter == blkdev.boot_drv_let ||
                           letter == dvd.drv_let || MountedDrive(letter)))
    --letter;
  if (letter < 'A')
    return;

  auto &task = *CurrentTask();
  auto *heap = adam_task->data_heap;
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

  // Drv2Let checks the current drive even for ::/Compiler/OpCodes.DD.
  bd.bd_signature=BD_SIGNATURE_VAL;
  bd.flags|=BDF_INITIALIZED;
  ram.dv_signature=DRV_SIGNATURE_VAL;
  auto *drive = task.cur_dv;
  auto *dir = task.cur_dir;
  const auto boot = blkdev.boot_drv_let;
  // AsmHashLoad reads through the drive map. Save the unused slot too,
  // since it can point to a drive record without a valid signature.
  auto *saved=blkdev.let_to_drv[letter-'A'];
  blkdev.let_to_drv[letter-'A']=&ram;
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
  blkdev.let_to_drv[letter-'A']=saved;
  Free(bd.RAM_dsk);
  BootHexLine("opcode resource checks ",
              uint64_t(missing) | (uint64_t(loaded)<<1) | (uint64_t(cached)<<2));
}

static void BootStartupReport(const CDrv &dv)
{
  size_t size;
  auto *src = FileRead(dv, "/StartOS.HC", size, adam_task->data_heap);
  if (!src)
    return;
  BootHexReport("StartOS.HC size ",size);
  BootHexLast(", hash ", BootFileHash(14695981039346656037ULL, src, size));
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
  auto *src = FileRead(dv, inputs.path_lex_probe, size, adam_task->data_heap);
  if (!src)
    return;
  constexpr char flags_source[] = "@A .7 '..' #\\\n// Comment\r\nP\x1F"
                                  "Q\x05" "9 \x80" "_\n/* Unterminated";
  BootHexReport("source lexer ",BootLexHash(reinterpret_cast<const char *>(src), 0));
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
  auto *src = FileRead(dv, inputs.path_lex_directives, size, heap);
  if (!src)
    return;
  if (!AsmHashLoad()) {
    Free(src);
    return;
  }
  auto *name = FileNameAbs(inputs.path_lex_directives, *adam_task);
  auto *nested = FileNameAbs("/LexNested.HH", *adam_task);
  auto *guide = FileNameAbs("LexGuide.DD.Z", *adam_task);
  uint64_t nested_arg = reinterpret_cast<uintptr_t>(nested);
  auto *link = nested ? MStrPrintCpp("FL:%s,1", 1, &nested_arg) : nullptr;
  const auto used = heap->used_u8s;
  struct { int64_t flags; uint64_t hash; } modes[]{{0,0},{CCF_AOT_COMPILE,0}};
  bool symbols = name && guide && link;
  for (auto &mode : modes) {
    const auto flags = mode.flags;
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
        LexSourceInit(cc, file, inputs.directive, flags, name, table);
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
    mode.hash = value;
  }
  BootSerialReport("source directives");
  for (const auto &mode : modes)
    BootHexField(" ", mode.hash);
  BootHexField(", heap ", heap->used_u8s == used);
  BootHexLast(", symbols ", symbols);
  Free(link);
  Free(guide);
  Free(nested);
  Free(name);
  Free(src);
}

static void BootDocLexReport(const CDrv &dv)
{
  CRedSeaDirEntry entry;
  if (!RedSeaFileFind(dv, dv.root_clus, "TextDemo.HC", entry, FUF_JUST_FILES))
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
    text_hash = BootLexHash(inputs.text_demo, 0, table);
    sprite_hash = BootLexHash(inputs.sprite_plot,
                              0, table);
    SYS_RUN_LEVEL = run_level;
    HashTableDelCpp(table);
  }
  BootHexReport("DolDoc source ",doc_hash);
  BootHexField(", text ", text_hash);
  BootHexField(", sprite ", sprite_hash);
  BootHexLast(", heap ", used == adam_task->data_heap->used_u8s);
}

struct CBootCompilerHeaps
{
  uint64_t data=AdamSourceHeapUsed(adam_task->data_heap);
  uint64_t code=AdamSourceHeapUsed(adam_task->code_heap);
  bool operator==(const CBootCompilerHeaps &) const=default;
};

static void BootAOTConstants(CCmpCtrl &cc,CLexFile &file,CHashTable *table)
{
  // The last four expressions need a global in the unfinished module.
  constexpr uint64_t expected[]{7,20,0x401C000000000000,8,2,4,4,2,
                                3,2,1,12,1,9,3,12};
  uint64_t mask=0;
  auto *p=inputs.aot_constants;
  for (unsigned i=0;p<inputs.aot_constants+sizeof(inputs.aot_constants);
       i++,p+=StrLen(p)+1) {
    LexSourceInit(cc,file,p,CCF_AOT_COMPILE,inputs.path_expression_probe,table);
    Lex(cc);
    CRawType type;
    auto *machine=LexExpression2Bin(cc,type);
    if (i>=sizeof(expected)/sizeof(*expected)) {
      if (!machine)
        mask|=1ULL<<i;
    } else if (machine && cc.token==';') {
      const auto value=CallHolyC0(machine);
      const bool string=i>=4 && i<=6;
      if (bool(cc.flags&CCF_HAS_MISC_DATA)==string &&
          (string ? value && !StrNCmpCpp(reinterpret_cast<const char *>(value),
                                         &"0123456"[expected[i]],8)
                  : value==expected[i]))
        mask|=1ULL<<i;
    }
    Free(machine);
    LexSourceDel(cc);
  }
  BootHexLast("AOT constants ",mask);
}

static void BootExpressionReport(const CDrv &dv)
{
  auto *heap = adam_task->data_heap;
  size_t size;
  auto *src = FileRead(dv, inputs.path_expression_probe, size, heap);
  if (!src)
    return;
  const CBootCompilerHeaps before;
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
                  inputs.path_expression_probe, table);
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
    BootAOTConstants(cc,file,table);
    LexSourceInit(cc, file, inputs.bad_expression, 0, inputs.path_expression_probe, table);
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
  BootHexReport("native expressions ",count);
  BootHexField(", hash ", hash);
  SerialPutS(", heap ");
  SerialPutHex(CBootCompilerHeaps{}==before);
  BootHexLast(", rejected ", rejected);
  AdamFixReport();
  Free(src);
}

static void BootCompilerTableDel(CHashTable *table)
{
  for (int64_t i = 0; i <= table->mask; ++i)
    for (auto *entry = table->body[i]; entry; entry = entry->next)
      if (entry->type & HTT_FUN) {
        auto *fun = reinterpret_cast<CHashFun *>(entry);
        // Only the fixture's own definitions have source links in this table.
        // A resolved plain extern can point directly into the kernel.
        if (fun->cls.sym.src_link && !(fun->cls.flags & FF__EXTERN)) {
          Free(fun->exe_addr);
          for (auto *member = fun->cls.member_lst_and_root; member;
               member = member->next)
            if (member->flags & MLF_STATIC)
              Free(member->static_data);
        }
      }
  HashTableDelCpp(table);
}

// Exercise declaration rollback in the indexed parser.
static bool BootExeCmdLine(CCmpCtrl &cc,uint64_t &result)
{
  CCmpState state{cc};
  Lex(state);
  return ExeCmdLine(state,result);
}

static void BootFunctionReport(const CDrv &dv)
{
  auto *heap = adam_task->data_heap;
  size_t size;
  auto *src = FileRead(dv, inputs.path_function_probe, size, heap);
  if (!src)
    return;
  // LexExcept flushes pending messages. Exclude earlier probes' input from
  // the compiler allocation balance.
  FlushMsgsCpp(adam_task);
  const CBootCompilerHeaps before;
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
                  inputs.path_function_probe, table);
    hash = 14695981039346656037ULL;
    CCmpState state{cc};
    for (Lex(state); cc.token != TK_EOF;) {
      uint8_t *machine;
      CRawType type;
      if (!LexStmt2Bin(state,machine,type)) {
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
                  inputs.series,
                  0, nullptr, table);
    Lex(state);
    command = ExeCmdLineRun(cc,result,nullptr,CExeInput::Tokens) && result == 42 &&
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

    auto reject=[&](const char *source) {
      LexSourceInit(cc,file,source,0,nullptr,table);
      bool failed=!BootExeCmdLine(cc,result) && !HashFind("Invalid",table,HTT_FUN);
      LexSourceDel(cc);
      return failed;
    };
    rejected=reject(inputs.bad_return) && reject(inputs.bad_parameters);
    for (auto *p=inputs.bad_calls;p<inputs.bad_calls+sizeof(inputs.bad_calls);p+=StrLen(p)+1)
      rejected&=reject(p);
    rejected&=reject(inputs.bad_break);
    rejected&=reject(inputs.bad_labels) && cc.error_cnt==1 && cc.warning_cnt==1;
    adam_task->last_fun = last_fun;
    adam_task->answer = answer;
    adam_task->answer_type = answer_type;
    adam_task->new_answer = new_answer;
    BootCompilerTableDel(table);
  }
  BootHexReport("native functions ",count);
  BootHexField(", hash ", hash);
  SerialPutS(", checks ");
  SerialPutHex(command | (abi << 1) | (rejected << 2) |
               ((CBootCompilerHeaps{}==before)<<3));
  SerialPutS("\r\n");
  AdamFixReport();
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
  BootProgramStart(path);
  if (auto *table = CmpAsmHashNew()) {
    CCmpCtrl cc;
    CLexFile file;
    LexSourceInit(cc, file, reinterpret_cast<const char *>(src), 0, path,
                  table);
    compiled = true;
    CCmpState state{cc};
    Lex(state);
    while (cc.token != TK_EOF) {
      uint8_t *machine;
      CRawType type;
      if (!LexStmt2Bin(state,machine,type)) {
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
  BootProgramFinish(path,compiled | ((heap->used_u8s == data_used &&
      adam_task->code_heap->used_u8s == code_used) << 1));
  Free(src);
}

static void BootTimeClockReport(const CDrv &dvd)
{
  CRedSeaDirEntry entry;
  size_t prefix;
  if (!MountedDrive('B') ||
      !RedSeaFileLookup(dvd,inputs.path_time_clock_probe,false,false,entry,prefix))
    return;
  auto *task=CurrentTask();
  auto *saved_dir=DirCurCpp(task,task);
  auto *home=StrNew("B:/",task->data_heap);
  if (saved_dir && home) {
    auto *saved_home=blkdev.home_dir;
    blkdev.home_dir=home;
    BootFileProgramReport(dvd,inputs.path_time_clock_probe);
    blkdev.home_dir=saved_home;
    CdCpp(saved_dir,false);
  }
  Free(home);
  Free(saved_dir);
}

static void BootRasterReport(const CDrv &dv)
{
  const auto raster=BootFileProgramReport(dv, inputs.path_raster_probe);
  if (!raster.okay)
    return;
  if (auto *ram = MountedDrive('B'))
    BootGuestFileReport(*ram, "/RasterProbe.GR.Z");
  BootProbeList(dv,inputs.path_probe_raster);
  BootHexLine("raster context ",reinterpret_cast<uintptr_t>(gr.dc->body));
  BootFileProgramReport(dv, inputs.path_lines);
}

static void BootDepthAllocReport()
{
  auto *dc = DCNewCpp(13, 5, nullptr, false);
  bool okay = false;
  if (dc) {
    auto *depth = DCDepthBufAllocCpp(dc);
    if (depth) {
      const auto address = reinterpret_cast<uintptr_t>(depth);
      const auto count = dc->width_internal * dc->height;
      for (int64_t i = 0; i < count; i++)
        depth[i] = i;
      depth = DCDepthBufAllocCpp(dc);
      okay = depth && reinterpret_cast<uintptr_t>(depth) == address &&
             depth == dc->depth_buf;
      for (int64_t i = 0; okay && i < count; i++)
        okay = depth[i] == INT32_MAX;
    }
    DCDelCpp(dc);
  }
  BootHexLine("depth buffer replacement ", okay);
}

static void BootGridReport(const CDrv &dv)
{
  auto draw = gr.fp_draw_ms;
  auto grid = ms_grid;
  if (!BootFileOkay(dv, inputs.path_grid) || gr.fp_draw_ms != draw)
    return;
  auto *before = reinterpret_cast<const uint8_t *>(&grid);
  auto *after = reinterpret_cast<const uint8_t *>(&ms_grid);
  for (size_t i = 0; i < sizeof(grid); ++i)
    if (before[i] != after[i])
      return;
  BootSerialReport("Grid restored the cursor and mouse grid\r\n");
}

// These parser tests inspect partial declarations, allocation balance and
// the distinction between a rejected statement and a throw from JIT code.
static CExeResult BootIndexed(const char *src)
{
  auto *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  if (!cc)
    return {};
  QueIns(*cc,*adam_task->last_cc);
  CCmpState state{*cc};
  Lex(state);
  CExeResult result{};
  result.okay=ExeCmdLine(state,result.value);
  result.exception=state.jit_exception;
  result.threw=state.jit_threw;
  result.parse_error=cc->error_cnt!=0;
  QueRem(*cc);
  CmpCtrlDelCpp(cc);
  return result;
}

static void BootTryReport(const CDrv &dvd, CTask &task)
{
  if (!BootFileOkay(dvd, inputs.path_try_probe))
    return;
  auto invalid=BootIndexed(inputs.bad_try);
  auto *outer=task.last_cc;
  auto linked=ExePutS(inputs.bad_try,nullptr,0);
  if (!invalid.okay && !invalid.exception && !linked.okay && linked.parse_error &&
      linked.threw && linked.exception==COMPILER_ERROR && task.last_cc==outer)
    BootSerialReport("try rejected missing catch\r\n");
  auto *ram = MountedDrive('B');
  if (!ram)
    return;
  constexpr const char *path = inputs.path_try_probe_bin_z;
  if (!BootCompileModule(inputs.path_try_probe,path))
    return;
  BootProgramStart(path);
  auto *mod = Load(*ram, path, task, LDF_JUST_LOAD);
  if (!mod || !LoadPass2(*mod))
    return;
  BootProgramFinish(path,1);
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
  if (!RedSeaFileLookup(dvd, probe, false, false, entry, prefix))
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
  if (!source || !RedSeaFileLookup(dv, inputs.path_red_sea_isoprobe, false, false,
                                  entry, prefix))
    return;

  // Keep the fixed-size file-operation test drive intact. Reserve space for
  // both source volumes plus the ISO headers and directory/bitmap overhead.
  auto *bd = BlkDevNextFreeSlotCpp('A', BDT_RAM);
  bd->max_blk = dv.size + source->size + 1024 - 1;
  if (BlkDevAddCpp(bd, INT64_MIN, false, true) != 1)
    return;
  auto run = BootFileProgramReport(dv, inputs.path_red_sea_isoprobe);
  if (auto *ram = MountedDrive('A'); ram && run.okay) {
    BootGuestFileReport(*ram, "/GuestBuild.ISO.C");
    BootGuestFileReport(*ram, "/GuestData.ISO.C");
  }
}

static void BootStreamReport(const CDrv &dv)
{
  auto run = BootFileProgramReport(dv, inputs.path_stream_probe);
  if (!run.okay)
    return;
  BootHexLine("source file result ",run.value);
  auto format = BootFileProgramReport(dv,inputs.path_stream_error_setup);
  auto *cc_head = reinterpret_cast<CCmpCtrl *>(&adam_task->next_cc);
  auto *except_head = reinterpret_cast<CExcept *>(&adam_task->next_except);
  const CBootCompilerHeaps before;
  auto invalid = BootIndexed(inputs.stream_invalid);
  bool heaps_ok=CBootCompilerHeaps{}==before;
  // Each missing argument leaves StrPrintJoin's initial buffer on the heap.
  // Adam can share one heap for code and data on small machines.
  auto expected=before;
  auto retained_buffer=[&]() {
    expected.data+=STR_LEN+sizeof(CMemUsed);
    if (adam_task->code_heap==adam_task->data_heap)
      expected.code=expected.data;
    return CBootCompilerHeaps{}==expected;
  };
  auto thrown = BootIndexed(inputs.stream_throw);
  heaps_ok&=retained_buffer();
  // The indexed compiler owns both stream frames. StreamFrames.HC
  // checks the public ExePutS path, where the caller keeps those frames.
  auto nested = BootIndexed(inputs.stream_nested);
  heaps_ok&=retained_buffer();
  auto recovery = BootIndexed(inputs.stream_recovery);
  bool clean = adam_task->last_cc == cc_head &&
               adam_task->next_cc == cc_head &&
               adam_task->last_except == except_head &&
               adam_task->next_except == except_head &&
               heaps_ok && CBootCompilerHeaps{}==expected;
  BootHexLine("stream checks ",(run.okay && format.okay && run.value == 164) |
               ((!invalid.okay && !invalid.exception) << 1) |
               ((!thrown.okay && thrown.exception == STR_PRINT_ERROR &&
                 !nested.okay && nested.exception == STR_PRINT_ERROR) << 2) |
               ((recovery.okay && recovery.value == 164 && clean) << 3));

  char label[STR_LEN+1];
  label[STR_LEN]='!';
  const uint64_t one=0x3ff0000000000000ULL;
  auto *row=StrPrintBuf(label,STR_LEN,"%9.4f",1,&one);
  unsigned checks=row==label && !StrCmpCpp(reinterpret_cast<uint8_t *>(row),
                                           reinterpret_cast<const uint8_t *>("   1.0000"));
  if (row!=label)
    Free(row);
  unsigned bit=2;
  for (uint64_t width:{STR_LEN-1,STR_LEN,STR_LEN*3}) {
    const uint64_t args[]{width,one};
    row=StrPrintBuf(label,STR_LEN,"%*.4f",2,args);
    if ((row==label)==(width<STR_LEN) && StrLen(row)==width && label[STR_LEN]=='!' &&
        !StrCmpCpp(reinterpret_cast<uint8_t *>(row+width-6),
                   reinterpret_cast<const uint8_t *>("1.0000")))
      checks|=bit;
    if (row!=label)
      Free(row);
    bit<<=1;
  }
  BootHexLine("range label checks ",checks | ((CBootCompilerHeaps{}==expected)<<4));
}

static void BootMemoryReport(const CDrv &dv)
{
  if (!BootFileOkay(dv, inputs.path_memory_probe))
    return;
  auto flag = sys_var_init_flag, value = sys_var_init_val;
  sys_var_init_flag = 1;
  sys_var_init_val = 0xA5;
  auto fill = BootIndexed(inputs.fill);
  sys_var_init_flag = flag;
  sys_var_init_val = value;
  auto call = BootIndexed(inputs.pointer_narrow);
  bool call_type = call.okay && call.value == 255 &&
                   adam_task->answer_type == RT_I64;
  auto byte = BootIndexed(inputs.read_byte);
  bool byte_type = byte.okay && byte.value == UINT64_MAX &&
                   adam_task->answer_type == RT_I64;
  const CBootCompilerHeaps before;
  auto global = BootIndexed(inputs.bad_global);
  auto local = BootIndexed(inputs.bad_local);
  auto *table = adam_task->hash_table;
  bool rejected = !global.okay && !local.okay &&
                  !HashFind("probe_bad", table, HTT_GLBL_VAR) &&
                  !HashFind("ProbeBad", table, HTT_FUN);
  bool clean=CBootCompilerHeaps{}==before;
  BootHexLine("memory type checks ",(fill.okay && fill.value == 2 * 0xA5A5) |
               ((call_type && byte_type) << 1) | (rejected << 2) | (clean << 3));
}

static void BootAggregateReport(const CDrv &dv)
{
  if (!BootFileOkay(dv, inputs.path_aggregate_probe))
    return;
  auto flag = sys_var_init_flag, value = sys_var_init_val;
  sys_var_init_flag = 1;
  sys_var_init_val = 0xA5;
  auto init = BootFileProgramReport(dv,inputs.path_aggregate_fill_probe);
  sys_var_init_flag = flag;
  sys_var_init_val = value;
  auto fwd = BootIndexed(inputs.forward_partial);
  auto *table = adam_task->hash_table;
  auto *pending = HashFind("AggPartial", table, HTT_CLASS);
  const CBootCompilerHeaps before;
  auto malformed = BootIndexed(inputs.bad_partial);
  auto omitted = BootIndexed(inputs.bad_array);
  auto *array = reinterpret_cast<CHashGlblVar *>(
      HashFind("agg_bad_array", table, HTT_GLBL_VAR));
  bool retained = !omitted.okay && array && array->data_addr &&
                  !array->size && array->dim.next && !array->dim.next->cnt;
  if (array) {
    HashRemove(&array->sym.hash, table);
    HashDel(&array->sym.hash);
  }
  auto stat = BootIndexed(inputs.bad_static);
  auto *still_pending = reinterpret_cast<CHashClass *>(
      HashFind("AggPartial", table, HTT_CLASS));
  bool clean = CBootCompilerHeaps{}==before &&
               !HashFind("agg_bad_array", table, HTT_GLBL_VAR) &&
               !HashFind("AggBadStatic", table, HTT_FUN);
  bool pending_ok = fwd.okay && !malformed.okay && still_pending &&
                    &still_pending->sym.hash == pending &&
                    (still_pending->flags & CF_EXTERN) && !still_pending->size;
  auto retry = BootIndexed(inputs.complete_partial);
  bool reused = HashFind("AggPartial", table, HTT_CLASS) == pending;
  BootHexLine("aggregate checks ",(init.okay && init.value == 0xA507A5) | (pending_ok << 1) |
               ((retained && !stat.okay && clean) << 2) |
               ((retry.okay && retry.value == 2 && reused) << 3));
}

static void BootClassRecordsReport(const CDrv &dv)
{
  if (!BootFileOkay(dv, inputs.path_class_records_probe))
    return;
  BootProbeList(dv,inputs.path_probe_classes);
  constexpr auto *name = "CClassRecordsNativeRetry";
  auto *table = adam_task->hash_table;
  uint64_t checks = 0;
  if (!HashFind(name, table, HTT_CLASS)) {
    const CBootCompilerHeaps before;
    auto forward=BootIndexed(inputs.forward_retry);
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
      const CBootCompilerHeaps declared;
      auto invalid = BootIndexed(inputs.bad_retry);
      if (!invalid.okay)
        checks |= 2;
      bool reset = HashFind(name, table, HTT_CLASS) == &cls->sym.hash &&
                   (cls->flags & CF_EXTERN) && !cls->size && !cls->neg_offset &&
                   !cls->member_cnt && !cls->member_lst_and_root &&
                   !cls->member_class_base_root &&
                   cls->last_in_member_lst == sentinel;
      if (reset)
        checks |= 4;
      if (CBootCompilerHeaps{}==declared)
        checks |= 8;
      if (!invalid.okay && reset) {
        auto retry = BootIndexed(inputs.complete_retry);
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
    const CBootCompilerHeaps after;
    if (after.data==before.data)
      checks |= 64;
    if (after.code==before.code)
      checks |= 128;
  }
  BootHexLine("class record recovery checks ",checks);
}

static void BootCompoundReport(const CDrv &dv)
{
  if (!BootFileOkay(dv, inputs.path_compound_probe))
    return;
  const CBootCompilerHeaps before;
  auto invalid = BootIndexed(inputs.bad_compound);
  auto clean=CBootCompilerHeaps{}==before;
  auto *symbol = HashFind("CompoundBad", adam_task->hash_table, HTT_FUN);
  BootHexLine("compound checks ",!invalid.okay && !symbol && clean);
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
  BootSerialReport(label);
  BootHexLast(" ",result);
}

static void BootExportGroup(const char *&p,const char *end)
{
  // Each module supplies a path, result symbol and serial label.
  // Resolve HashCaller's pending imports between the two groups.
  while (p && p<end) {
    const auto *path=p;
    p+=StrLen(p)+1;
    if (!*path || p>=end) break;
    const auto *symbol=p;
    p+=StrLen(p)+1;
    if (!*symbol || p>=end || !*p) break;
    BootProbeReport(*adam_task->cur_dv,*adam_task,path,symbol,p);
    p+=StrLen(p)+1;
  }
}

static void BootCmpReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram || !BootFileOkay(dvd, inputs.path_cmp_probe_runner))
    return;
  auto *file = HashFind("CmpProbeResult", task.hash_table, HTG_TYPE_MASK);
  auto *rejected = HashFind("CmpStaleExport", task.hash_table, HTG_TYPE_MASK);
  SerialPutS(file || rejected ? "UnholyOS: early AOT symbols\r\n"
                             : "UnholyOS: AOT symbols isolated\r\n");
  size_t size;
  auto *map = FileRead(*ram, inputs.path_cmp_output_map_z, size, task.data_heap);
  if (map) {
    BootSerialReport(inputs.report_aot_map);
    SerialPutS(reinterpret_cast<const char *>(map));
    Free(map);
  }
  BootProbeReport(*ram, task, inputs.path_cmp_output_bin_z, "CmpProbeResult",
                  "AOT result");
  BootProgramStart(inputs.path_cmp_print_bin_z);
  auto *print = Load(*ram, inputs.path_cmp_print_bin_z, task, LDF_JUST_LOAD);
  if (print && LoadPass2(*print))
    BootProgramFinish(inputs.path_cmp_print_bin_z,1);
  BootGuestFileReport(*ram, inputs.path_cmp_output_bin_z);
}

static void BootImportReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram || !BootFileOkay(dvd, inputs.path_import_build))
    return;
  auto *caller = Load(*ram, inputs.path_import_caller_bin_z, task, LDF_JUST_LOAD);
  if (!caller || !BootPendingImport(task, "/ImportCaller", "NativeLinkAdd") ||
      !BootPendingImport(task, "/ImportCaller", "NativeLinkBias"))
    return;
  if (!Load(*ram, inputs.path_import_provider_bin_z, task) ||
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
    BootSerialReport(inputs.report_aot_alias);
  // LoadOneImport sees a forward function's UndefinedExtern address.
  // Load before the declarations so both names have pending patch sites.
  auto *late=Load(*ram,inputs.path_import_late_bin_z,task,LDF_JUST_LOAD);
  if (!late)
    return;
  auto *fn=BootPendingImport(task,"/ImportLate","NativeLateFn");
  auto *data=BootPendingImport(task,"/ImportLate","NativeLateData");
  if (!fn || !data || !BootFileOkay(dvd,inputs.path_late_import_decls) ||
      BootPendingImport(task,"/ImportLate","NativeLateFn")!=fn ||
      BootPendingImport(task,"/ImportLate","NativeLateData")!=data ||
      !BootFileOkay(dvd, inputs.path_import_extern) ||
      HashSingleTableFind("NativeLateFn", task.hash_table,
                          HTT_IMPORT_SYS_SYM) ||
      HashSingleTableFind("NativeLateData", task.hash_table,
                          HTT_IMPORT_SYS_SYM) ||
      !LoadPass2(*late))
    return;
  auto missing = ExePutS(inputs.missing_extern, nullptr, 0);
  auto illegal = ExePutS(inputs.illegal_import, nullptr, 0);
  if (!missing.okay && missing.exception == 0x7478456665646E55 &&
      !illegal.okay && !HashFind("BadNativeImport", task.hash_table, HTG_TYPE_MASK))
    BootSerialReport(inputs.report_import_reject);
  BootGuestFileReport(*ram, inputs.path_import_caller_bin_z);
  BootGuestFileReport(*ram, inputs.path_import_provider_bin_z);
}

static void BootAsmReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram || !BootFileOkay(dvd, inputs.path_asm_build))
    return;
  BootProbeList(dvd,inputs.path_probe_asm);
  auto goto_missing = BootIndexed(inputs.missing_label);
  auto goto_duplicate = BootIndexed(inputs.duplicate_label);
  if (!goto_missing.okay && !goto_duplicate.okay &&
      !HashFind("GotoMissing", task.hash_table, HTT_FUN) &&
      !HashFind("GotoDuplicate", task.hash_table, HTT_FUN))
    BootSerialReport(inputs.report_goto_labels);
  auto rejected = BootIndexed(inputs.bad_asm);
  auto inline_rejected = BootIndexed(inputs.bad_inline);
  if (!rejected.okay && !inline_rejected.okay &&
      !HashFind("_ASM_REJECTED", task.hash_table, HTT_EXPORT_SYS_SYM) &&
      !HashFind("_INLINE_ASM_REJECTED", task.hash_table, HTT_EXPORT_SYS_SYM) &&
      !HashFind("InlineAsmRejected", task.hash_table, HTT_FUN))
    BootSerialReport(inputs.report_asm_local);
  for (const char *path=inputs.asm_modules;
       *path;path+=StrLen(path)+1) {
    BootProgramStart(path);
    auto *module = Load(*ram, path, task, LDF_JUST_LOAD);
    if (!module || !LoadPass2(*module))
      return;
    BootProgramFinish(path,1);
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
    BootSerialReport(inputs.report_asm_modes);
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
    BootSerialReport(inputs.report_asm_mode_bytes);
}

static bool BootAsmBranchCheck(const CTask &task)
{
  static constexpr struct
  {
    const char *name;
    uint8_t offset, size;
    uint8_t bytes[5];
    uint8_t result;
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
  if (!ram || !BootFileOkay(dvd, inputs.path_asm_branch_probe) ||
      !BootAsmBranchCheck(task))
    return;
  BootSerialReport(inputs.report_jit_branches);

  auto forward = BootFileProgramReport(dvd,inputs.path_short_jump_forward);
  auto backward = BootFileProgramReport(dvd,inputs.path_short_jump_backward);
  if (forward.parse_error && backward.parse_error &&
      !HashFind("_BRANCH_FAR_FORWARD", task.hash_table, HTT_EXPORT_SYS_SYM) &&
      !HashFind("_BRANCH_FAR_BACKWARD", task.hash_table, HTT_EXPORT_SYS_SYM))
    BootSerialReport(inputs.report_branch_range);

  constexpr const char *path = inputs.path_asm_branch_probe_bin_z;
  auto *mod = Load(*ram, path, task, LDF_JUST_LOAD);
  if (mod && LoadPass2(*mod) && BootAsmBranchCheck(task)) {
    BootSerialReport(inputs.report_aot_branches);
    BootGuestFileReport(*ram, path);
  }

  constexpr const char *imports = inputs.path_asm_branch_import_bin_z;
  mod = Load(*ram, imports, task, LDF_JUST_LOAD | LDF_SILENT);
  if (!mod)
    return;
  auto *entry = reinterpret_cast<const CHashExport *>(
      HashFind("_BRANCH_IMPORT", task.hash_table, HTT_EXPORT_SYS_SYM));
  if (!entry)
    return;
  auto target = ExePutS(inputs.branch_import,
                        nullptr, 0);
  constexpr uint8_t bytes[]{0xEB, 8, 0xE9, 5, 0, 0xE9, 0, 0, 0, 0};
  auto *code = reinterpret_cast<const uint8_t *>(entry->val);
  for (size_t i = 0; i < sizeof(bytes); i++)
    if (code[i] != bytes[i])
      return;
  uint64_t value;
  if (target.okay && LoadPass2(*mod) && CallHolyC0Checked(code, &value) &&
      value == 46) {
    BootSerialReport(inputs.report_branch_imports);
    BootGuestFileReport(*ram, imports);
  }
}

static CDrv *BootCompileRunReport(const CDrv &dvd,const char *source,const char *path)
{
  if (!BootFileOkay(dvd, source))
    return nullptr;
  auto *ram = MountedDrive('B');
  if (!ram || !BootCompileModule(source,path))
    return nullptr;
  BootProgramStart(path);
  bool okay = Load(*ram, path, *adam_task) != nullptr;
  BootProgramFinish(path,okay);
  return okay ? ram : nullptr;
}

static void BootSchedulerReport(const CDrv &dvd)
{
  constexpr const char *path=inputs.path_scheduler_probe_bin_z;
  auto *ram=BootCompileRunReport(dvd,inputs.path_scheduler_probe,path);
  if (!ram)
    return;
  SleepCpp(2 * DYING_JIFFIES + 10);
  // This probe runs before the Adam server enables WinMgrTask's cleanup.
  TaskKillDying();
  auto *cpu = CurrentCPU();
  if (cpu->next_dying == reinterpret_cast<CTaskDying *>(&cpu->next_dying) &&
      adam_task->next_task == sys_winmgr_task &&
      adam_task->last_task == sys_winmgr_task &&
      sys_winmgr_task->next_task == adam_task &&
      sys_winmgr_task->last_task == adam_task)
    BootSerialReport(inputs.report_reaped);
  BootGuestFileReport(*ram, path);
}

static void BootJobReport(const CDrv &dvd)
{
  constexpr const char *path=inputs.path_job_probe_bin_z;
  if (auto *ram=BootCompileRunReport(dvd,inputs.path_job_probe,path))
    BootGuestFileReport(*ram, path);
}

static void BootKeyboardReport(const CDrv &dvd)
{
  BootFileProgramReport(dvd, inputs.path_keyboard_probe);
  auto level = SYS_RUN_LEVEL;
  SYS_RUN_LEVEL |= RLF_DOC;
  BootFileProgramReport(dvd, inputs.path_msg_loop);
  SYS_RUN_LEVEL = level;
}

static void BootAsmListingReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram)
    return;
  constexpr const char *path = inputs.path_asm_listing_probe;
  size_t size;
  auto *src = FileRead(dvd, path, size, task.data_heap);
  if (!src)
    return;
  BootProgramStart(path);
  auto raw = ExePutS(reinterpret_cast<const char *>(src), path, 0);
  Free(src);
  if (!raw.okay)
    return;
  BootProgramFinish(path,1);
  auto called = ExePutS(inputs.asm_values, nullptr, 0);
  if (!called.okay || called.value != 42)
    return;

  BootSerialReport(inputs.report_listing_start);
  auto run_level = SYS_RUN_LEVEL;
  SYS_RUN_LEVEL |= RLF_DOC;
  bool built=BootCompileModule(path,inputs.path_asm_listing_probe_bin_z);
  SYS_RUN_LEVEL = run_level;
  if (!built)
    return;
  BootSerialReport(inputs.report_listing_end);
  auto *module = Load(*ram, inputs.path_asm_listing_probe_bin_z, task, LDF_JUST_LOAD);
  if (!module || !LoadPass2(*module))
    return;
  called = ExePutS(inputs.asm_values, nullptr, 0);
  if (called.okay && called.value == 42) {
    BootSerialReport(inputs.report_listing_result);
    BootGuestFileReport(*ram, inputs.path_asm_listing_probe_bin_z);
  }
}

static void BootFixedAsmReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  CRedSeaDirEntry fixture;
  size_t prefix;
  constexpr uint8_t payload[]{0xB8, 42, 0, 0, 0, 0xC3};
  if (!ram ||
      !RedSeaFileLookup(dvd, inputs.path_fixed_asm, false, false, fixture, prefix) ||
      !RedSeaFileWrite(*ram, inputs.path_fixed_payload_bin, payload, sizeof(payload), 0,
                       0) ||
      !BootFileOkay(dvd, inputs.path_fixed_asm))
    return;

  auto symbol = [&](const char *name) {
    return reinterpret_cast<const CHashExport *>(
        HashFind(name, task.hash_table, HTT_EXPORT_SYS_SYM));
  };
  auto missing = BootFileProgramReport(dvd,inputs.path_bin_file_missing);
  auto malformed = BootFileProgramReport(dvd,inputs.path_bin_file_malformed);
  auto *empty = symbol("_FIXED_ASM_MISSING");
  if (missing.okay && malformed.parse_error && !symbol("_FIXED_ASM_BAD_FILE") &&
      empty && *reinterpret_cast<const uint8_t *>(empty->val) == 0xC3)
    BootSerialReport(inputs.report_binfile_reject);

  auto *jit = symbol("_FIXED_ASM_BYTES");
  if (!jit)
    return;
  auto rejected = BootIndexed(inputs.bad_origin);
  auto misplaced = BootIndexed(inputs.misplaced_origin);
  auto duplicate=BootIndexed(inputs.duplicate_origin);
  auto in_fun=BootIndexed(inputs.function_origin);
  if (!rejected.okay && !misplaced.okay && !duplicate.okay && !in_fun.okay &&
      !symbol("_FIXED_ASM_REJECTED") &&
      *reinterpret_cast<const uint8_t *>(jit->val) == payload[0])
    BootSerialReport(inputs.report_org_reject);

  auto *dest = CAlloc(4096, task.code_heap);
  if (!dest)
    return;
  const uint64_t address = reinterpret_cast<uintptr_t>(dest);
  auto *src = MStrPrintCpp(
      "#define FIXED_IMAGE_ORG 0x%X\n#include \"::/FixedImage.HC\"\n", 1,
      &address);
  bool wrote = src && RedSeaFileWrite(*ram, inputs.path_fixed_image_build,
                                      reinterpret_cast<const uint8_t *>(src),
                                      StrLen(src), 0, 0);
  Free(src);
  if (!wrote)
    return;
  auto built = ExePutS(inputs.build_fixed,
                       nullptr, 0);
  if (!built.okay || built.value)
    return;

  size_t file_size;
  auto *file = FileRead(*ram, inputs.path_fixed_image_bin, file_size, task.data_heap);
  if (file && file_size >= sizeof(CBinFile)) {
    reinterpret_cast<CBinFile *>(file)->patch_table_offset = file_size;
    if (RedSeaFileWrite(*ram, inputs.path_fixed_bad_bin, file, file_size, 0, 0) &&
        !Load(*ram, inputs.path_fixed_bad_bin, task, LDF_JUST_LOAD) &&
        !symbol("_FIXED_IMAGE") && !*reinterpret_cast<uint64_t *>(dest))
      BootSerialReport(inputs.report_fixed_reject);
  }
  Free(file);
  BootProgramStart(inputs.path_fixed_image_bin);
  auto *mod = Load(*ram, inputs.path_fixed_image_bin, task, LDF_JUST_LOAD);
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
    BootProgramFinish(inputs.path_fixed_image_bin,1);
    BootGuestFileReport(*ram, inputs.path_fixed_image_bin);
  }
}

static void BootSwitchReport(const CDrv &dvd, CTask &task)
{
  auto *ram = MountedDrive('B');
  if (!ram || !BootFileOkay(dvd, inputs.path_switch_build))
    return;
  BootFileProgramsReport(dvd,"NullCase\0SubSwitch\0SwitchProbe\0");
  auto rejected=[&](const char *source,const char *name) {
    auto result=BootIndexed(source);
    return !result.okay && result.parse_error && !result.threw &&
           !HashFind(name,task.hash_table,HTT_FUN);
  };
  if (rejected(inputs.duplicate_case,"DuplicateCase"))
    BootSerialReport(inputs.report_duplicate_case);
  if (rejected(inputs.wide_case,"WideCase") && rejected(inputs.wrap_case,"WrapCase") &&
      rejected(inputs.empty_case,"EmptyCase"))
    BootSerialReport(inputs.report_switch_range);

  constexpr const char *path = inputs.path_switch_probe_bin_z;
  BootProgramStart(path);
  auto *module = Load(*ram, path, task, LDF_JUST_LOAD);
  if (!module || !LoadPass2(*module))
    return;
  BootProgramFinish(path,1);
  BootGuestFileReport(*ram, path);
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
  BootHexLine("ATA partial sectors ",okay);
}

template <typename T> static bool BootFifoCheck(const CFifo<T> *f, size_t size)
{
  return reinterpret_cast<uintptr_t>(f) >= MEM_HEAP_BASE &&
         MSize(f) >= sizeof(*f) &&
         reinterpret_cast<uintptr_t>(f->buf) >= MEM_HEAP_BASE &&
         MSize(f->buf) >= size * sizeof(T) && f->mask == int64_t(size - 1);
}

extern "C" void MsHardDrvrInstallHC(),ExitHC();

void BootPreCompilerProbe()
{
  static volatile uint8_t boot_bss_cookie;
  const auto bss_start=reinterpret_cast<uintptr_t>(__bss_start);
  const auto bss_end=reinterpret_cast<uintptr_t>(__bss_end);
  const auto bss_size=bss_end-bss_start;
  const bool bss_ok=!boot_bss_cookie && ChkPtrRange(__bss_start,bss_size) &&
      !ChkPtrRange(__bss_start,bss_size+1) && !ChkPtr(__bss_end);
  boot_bss_cookie=1;
  BootHexReport("native BSS start ",bss_start);
  BootHexField(", end ",bss_end);
  BootHexField(", PML2 ",MEM_PML2);
  BootHexLast(", checks ",bss_ok);
  BootHexLine("PS/2 heap FIFOs ",BootFifoCheck(kbd.fifo, 8) &&
               BootFifoCheck(kbd.fifo2, 0x1000) &&
               BootFifoCheck(kbd.scan_code_fifo, 0x1000) &&
               BootFifoCheck(ms_hard.fifo, 8) &&
               BootFifoCheck(ms_hard.fifo2, 0x1000));
  auto *installer=adam_task->next_task;
  auto *stack=installer ? reinterpret_cast<const uintptr_t *>(installer->rsp) : nullptr;
  BootHexLine("PS/2 installer queued ",stack && installer!=adam_task &&
              installer->parent_task==adam_task && installer->next_task==adam_task &&
              installer->rip==reinterpret_cast<int64_t>(MsHardDrvrInstallHC) &&
              stack[0]==reinterpret_cast<uintptr_t>(ExitHC) && !stack[1]);
  BootHexReport((SYS_BOOT_SRC&0xFFFF)==BOOT_SRC_HARDDRV?
                "hard-drive boot block ":"DVD LBA ",SYS_BOOT_BLK);
  BootHexField(", source ", SYS_BOOT_SRC & 0xFFFF);
  BootHexField(", shift ", SYS_BOOT_SRC >> 16);
  BootHexField(", E820 entries ", SYS_E820_COUNT);
  BootHexField(", physical space ", MEM_PHYSICAL_SPACE);
  BootHexField(", mapped space ", MEM_MAPPED_SPACE);
  BootHexField(", PML4 ", MEM_PML4);
  BootHexField(", heap base ", MEM_HEAP_BASE);
  BootHexField(", run level ", SYS_RUN_LEVEL);
  BootHexField(", heap limit ", MEM_HEAP_LIMIT);
  BootHexField(", data pool ", reinterpret_cast<uintptr_t>(SYS_DATA_BP));
  BootHexField(", uncached alias ", dev.uncached_alias);
  BootHexField(", device ranges ",
               reinterpret_cast<uintptr_t>(&dev.mem32_head));
  BootHexField(", cache line ", sys_cache_line_width);
  BootHexField(", focus ", reinterpret_cast<uintptr_t>(sys_focus_task));
  BootHexField(", macro queue ", reinterpret_cast<uintptr_t>(&sys_macro_head));
  BootHexField(", reverse bits ", reinterpret_cast<uintptr_t>(rev_bits_table));
  BootHexField(", set bits ", reinterpret_cast<uintptr_t>(set_bits_table));
  BootHexField(", ext slots ", reinterpret_cast<uintptr_t>(ext));
  BootHexField(", pow10 ", reinterpret_cast<uintptr_t>(pow10_I64));
  BootHexField(", IDT ", reinterpret_cast<uintptr_t>(dev.idt));
  BootHexField(", counters ", reinterpret_cast<uintptr_t>(&cnts));
  BootHexField(", timer read ",SysTimerRead());
  BootHexField(", PCI directory ", SYS_PCIBIOS_SERVICE_DIR);
  BootHexField(", PCI service ", SYS_PCI_SERVICES);
  BootHexField(", PCI host ",PCIReadU32(0,0,0,0));
  BootHexField(", HPET read ",cnts.HPET_freq?HPET():0);
  BootHexField(", raw screen ",
               reinterpret_cast<uintptr_t>(text.raw_scrn_image));
  BootHexLast(", compiler imports ",
               reinterpret_cast<uintptr_t>(&compiler_imports));
  if (adam_task->cur_dv && (SYS_BOOT_SRC&0xFFFF)==BOOT_SRC_DVD)
    BootDVDReport(*adam_task->cur_dv);
  else if ((SYS_BOOT_SRC&0xFFFF)==BOOT_SRC_DVD)
    BootSerialReport("Could not mount the boot DVD\r\n");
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

// Some programs normally run in a user task. The boot harness runs them
// on Adam before its server loop can dispatch their CPU 0 workers.
static bool serve_spawns;

void BootProbeServeSpawn(CJob *job)
{
  if (!serve_spawns)
    return;
  auto &ctrl=*job->ctrl;
  auto flags=JobCtrlLock(ctrl,true);
  if (job->flags&JOBF_DISPATCHED)
    JobCtrlUnlock(ctrl);
  else {
    // Leave pending window messages and other clients' jobs in order.
    QueRem(*job);
    QueIns(*job,*reinterpret_cast<CJob *>(&ctrl.next_waiting));
    CallHolyC2(reinterpret_cast<uintptr_t>(JobRunOneHC),flags,reinterpret_cast<uintptr_t>(&ctrl));
  }
  SetRFlags(flags);
}

void BootProbe()
{
  BootHexLine("native graphics setup ",gr_native_init);
  BootHexReport("text base ",reinterpret_cast<uintptr_t>(gr.text_base));
  BootHexLast(", compiler run level ", SYS_RUN_LEVEL);
  if (FileFindCpp("::/Doc/EdPullDown.DD",nullptr,FUF_JUST_FILES|FUF_Z_OR_NOT_Z))
    BootHexLine("editor menu ",reinterpret_cast<uintptr_t>(adam_task->cur_menu));
  auto &task=*adam_task;
  if (task.cur_dv) {
    const auto &dvd=*task.cur_dv;
    if (!BootSourcesRead(dvd))
      return;
    // Keep raw fixture traces out of Adam's terminal.
    const auto was_raw=RawCpp(true);
    const auto doc_level=SYS_RUN_LEVEL&RLF_DOC;
    const bool full_screen=FileFindCpp(inputs.path_raster_probe,nullptr,FUF_JUST_FILES);
    // The pre-DolDoc fixtures use a user task's starting directory.
    auto *home=full_screen ? DirContextNewCpp("/Home",false,false,true) : nullptr;
    const auto left=task.win_left,right=task.win_right;
    const auto top=task.win_top,bottom=task.win_bottom;
    if (full_screen) {
      // The startup test ISO also runs the pre-DolDoc compiler fixtures.
      SYS_RUN_LEVEL&=~RLF_DOC;
      WinHorzCpp(0,TEXT_COLS-1,&task);
      WinVertCpp(0,TEXT_ROWS-1,&task);
    }
    auto *trace=KeyDevAddCpp(reinterpret_cast<uintptr_t>(BootProbePutKeyHC),
                            reinterpret_cast<uintptr_t>(BootProbePutSHC),
                            0x50000000,false);
    BootFileProgramReport(dvd,inputs.path_spawn_local_queue);
    serve_spawns=true;
    // The private boot programs share a project prelude. Drop its macro
    // before Adam hands the terminal to interactive programs.
    BootFileProgramReport(dvd,inputs.path_probe_project);
    auto *project=HashSingleTableFind("Cmp",task.hash_table,HTT_DEFINE_STR);
    size_t groups_size;
    auto *groups=BootProbeListRead(dvd,inputs.path_probe_groups,groups_size);
    const char *group=groups,*groups_end=groups?groups+groups_size:nullptr;
    BootProbeList(dvd,inputs.path_probe_files);
    BootAOTProgramsReport(dvd);
    BootProbeGroup(dvd,group,groups_end);
    BootLateImportReport(dvd, task);
    BootHostModuleReport(dvd, task);
    BootNativeImportReport(dvd, task);
    BootProbeGroup(dvd,group,groups_end);
    if (MountedDrive('C')) {
      BootFileProgramReport(dvd,inputs.path_ata_partitions_probe);
      BootFileProgramReport(dvd,inputs.path_fat32_read_probe);
      if (BootFileOkay(dvd,inputs.path_ata_write_probe))
        BootATAByteReport(*MountedDrive('C'));
      BootProbeList(dvd,inputs.path_probe_storage);
    }
    BootProbeGroup(dvd,group,groups_end);
    BootStartupReport(dvd);
    BootLexReport(dvd);
    BootDirectiveReport(dvd);
    BootDocLexReport(dvd);
    // The remaining programs exercise user commands on Adam, with
    // BootProbeServeSpawn handling their CPU 0 jobs. Their deliberate
    // compiler errors belong to the command loop, after startup.
    const auto level=__atomic_fetch_or(&SYS_RUN_LEVEL,RLF_ADAM_SERVER,__ATOMIC_RELEASE);
    BootProbeGroup(dvd,group,groups_end);
    BootExpressionReport(dvd);
    BootFunctionReport(dvd);
    BootFileProgramReport(dvd, inputs.path_print);
    BootPrintReport(dvd, inputs.path_print_source_probe);
    BootStreamReport(dvd);
    BootMemoryReport(dvd);
    BootFileProgramReport(dvd, inputs.path_sub_int_access);
    BootAggregateReport(dvd);
    BootCompoundReport(dvd);
    BootModuleReport(dvd, task);
    size_t export_size;
    auto *exports=BootProbeListRead(dvd,inputs.path_probe_exports,export_size);
    const char *next=exports,*end=exports?exports+export_size:nullptr;
    BootExportGroup(next,end);
    auto *hash_caller =
        Load(dvd, "/HashCaller.BIN", task, LDF_JUST_LOAD);
    if (hash_caller &&
        BootPendingImport(task, "/HashCaller", "HashTargetFn") &&
        BootPendingImport(task, "/HashCaller", "HashTargetVar")) {
      BootProbeReport(*task.cur_dv,task,"/HashProbe.BIN","HashProbeResult","hash probe");
      if (!HashSingleTableFind("HashTargetFn", task.hash_table,
                               HTT_IMPORT_SYS_SYM) &&
          !HashSingleTableFind("HashTargetVar", task.hash_table,
                               HTT_IMPORT_SYS_SYM) &&
          LoadPass2(*hash_caller))
        BootSerialReport("typed imports resolved\r\n");
    }
    BootExportGroup(next,end);
    Free(exports);
    BootProbeList(dvd,inputs.path_probe_records,CProbeRun::Record);
    if (HashFind("VarInitStringCheck", task.hash_table, HTT_EXPORT_SYS_SYM) &&
        HashFind("var_init_rows", task.hash_table, HTT_EXPORT_SYS_SYM))
      BootSerialReport("AOT default exports\r\n");
    BootStagedLoadReport(dvd, inputs.path_load_api_probe,
                         "::/LoadApiConsumer.BIN", "B:/LoadApiConsumer.BIN",
                         "UnholyOS: Load API input bytes verified\r\n");
    BootStagedLoadReport(dvd, inputs.path_load_pass2_probe,
                         "::/LateImportConsumer.BIN",
                         "B:/LateImportConsumer.BIN",
                         "UnholyOS: LoadPass2 input bytes verified\r\n");
    BootSourceModuleReport(dvd, task, inputs.path_assert_warning_probe);
    BootProbeGroup(dvd,group,groups_end);
    BootClassRecordsReport(dvd);
    BootSourceModuleReport(dvd, task, inputs.path_last_class_probe);
    BootCmpReport(dvd, task);
    BootImportReport(dvd, task);
    BootAsmReport(dvd, task);
    BootAsmBranchReport(dvd, task);
    BootAsmListingReport(dvd, task);
    BootSchedulerReport(dvd);
    BootJobReport(dvd);
    BootKeyboardReport(dvd);
    BootProbeGroup(dvd,group,groups_end);
    if (BootFileOkay(dvd, inputs.path_dcprobe))
      if (auto *ram = MountedDrive('B'))
        BootGuestFileReport(*ram, "/DCProbe.GR.Z");
    BootProbeGroup(dvd,group,groups_end);
    BootRasterReport(dvd);
    if (full_screen)
      BootDepthAllocReport();
    BootProbeGroup(dvd,group,groups_end);
    BootProbeList(dvd,inputs.path_probe_functions,CProbeRun::Module);
    BootGridReport(dvd);
    BootProbeGroup(dvd,group,groups_end);
    BootProbeList(dvd,inputs.path_probe_modules,CProbeRun::Module);
    if (BootFileOkay(dvd, inputs.path_fifo_probe)) {
      auto *fun = reinterpret_cast<CHashFun *>(
          HashFind("FifoProbe", task.hash_table, HTT_FUN));
      auto *heap = task.data_heap;
      const auto used = heap->used_u8s;
      uint64_t result = 0;
      bool okay = fun && CallHolyC0Checked(
          reinterpret_cast<const uint8_t *>(fun->exe_addr), &result) &&
          result == 0x1FF && heap->used_u8s == used;
      BootHexLine("FIFO heap cleanup ",okay);
    }
    BootTimeClockReport(dvd);
    BootFileProgramReport(dvd, inputs.path_file_operations_probe);
    {
      auto run_level = SYS_RUN_LEVEL;
      SYS_RUN_LEVEL |= RLF_DOC;
      BootProbeGroup(dvd,group,groups_end);
      SYS_RUN_LEVEL = run_level;
    }
    if (BootFileOkay(dvd, inputs.path_doc_callback)) {
      auto thrown = ExePutS(inputs.callback_throw, nullptr, 0);
      auto cleanup = ExePutS(inputs.callback_check, nullptr, 0);
      BootHexLine("document callback propagation ",
                  !thrown.okay && thrown.exception==0x4243636F44 &&
                  cleanup.okay && cleanup.value==1);
    }
    BootTryReport(dvd, task);
    BootProbeGroup(dvd,group,groups_end);
    Free(groups);
    if (BootFileOkay(dvd,inputs.path_font_text_probe)) {
      auto glyph=text.font[255];
      BootFileProgramReport(dvd,inputs.path_ext_chars);
      BootHexLine("extended character glyph ",text.font[255]);
      text.font[255]=glyph;
    }
    BootSoundReport(dvd, task);
    BootFileProgramReport(dvd, inputs.path_date_offset_probe);
    if (BootFileOkay(dvd,inputs.path_prompt_probe))
      BootFileProgramReport(dvd,inputs.path_prompt);
    BootFileProgramReport(dvd, inputs.path_asm_listing_scope);
    BootFixedAsmReport(dvd, task);
    BootSwitchReport(dvd, task);
    BootISOReport(dvd);
    if (!(level&RLF_ADAM_SERVER))
      __atomic_fetch_and(&SYS_RUN_LEVEL,~RLF_ADAM_SERVER,__ATOMIC_RELEASE);
    serve_spawns=false;
    if (project)
      HashRemDelCpp(project,task.hash_table,1);
    if (trace)
      KeyDevRemCpp(trace);
    DirContextDelCpp(home,true);
    if (full_screen) {
      WinHorzCpp(left,right,&task);
      WinVertCpp(top,bottom,&task);
      SYS_RUN_LEVEL=(SYS_RUN_LEVEL&~RLF_DOC)|doc_level;
    }
    RawCpp(was_raw);
  }
}
