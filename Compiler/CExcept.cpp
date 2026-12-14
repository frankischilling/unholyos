#include "CompilerB.hpp"

extern "C" CDocEntryBase *DocPutLineCpp(CDoc *doc, CDocEntryBase *entry);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" void PrintErrCpp(const char *fmt, int64_t argc, const uint64_t *argv,
                            const uintptr_t *frame);
extern "C" void PrintWarnCpp(const char *fmt, int64_t argc, const uint64_t *argv,
                             const uintptr_t *frame);
extern "C" void AdamErrCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" void FixSetCpp(const char *filename, int64_t line);

extern "C" void LexPutTokenCpp(const CCmpCtrl &cc)
{
  PutS("\"");
  const auto token = cc.token;
  const uint64_t str = reinterpret_cast<uintptr_t>(cc.cur_str);
  const uint64_t integer = cc.cur_i64;
  switch (token) {
  case TK_IDENT:
  case TK_STR:
    PrintCpp("%s", 1, &str);
    break;
  case TK_I64:
    PrintCpp("INT:%X", 1, &integer);
    break;
  case TK_CHAR_CONST:
    PrintCpp("U8:%X", 1, &integer);
    break;
  case TK_F64:
    PrintCpp("FLOAT:%e", 1, &cc.cur_f64);
    break;
  case '\n':
    PutS("<NEW_LINE>");
    break;
  default:
    if (uint64_t(token) < 512 &&
        (char_bmp_displayable[token / 32] >> (token & 31) & 1)) {
      const char text[]{char(token), 0};
      PutS(text);
    } else {
      const uint64_t value = token;
      PrintCpp("T:%X", 1, &value);
    }
    break;
  }
  PutS("\" ");
}

const char *LexPutLine(const CLexFile &file, const char *start)
{
  if (!start)
    return nullptr;
  if (file.flags & LFSF_DOC) {
    auto *entry = reinterpret_cast<CDocEntryBase *>(const_cast<char *>(start));
    return reinterpret_cast<const char *>(DocPutLineCpp(file.doc, entry));
  }

  auto *p = start;
  while (*p && *p != '\r' && *p != '\n') {
    char text[]{*p++, 0};
    PutS(text);
  }
  if (char eol = *p) {
    ++p;
    if ((*p == '\r' || *p == '\n') && *p != eol)
      ++p;
  }
  PutS("\n");
  return p;
}

extern "C" const char *LexPutLineCpp(const CCmpCtrl &cc, const char *start)
{
  return cc.lex_include_stk ? LexPutLine(*cc.lex_include_stk, start) : nullptr;
}

void LexPutPos(const CCmpCtrl &cc)
{
  LexPutTokenCpp(cc);
  if (const auto *file = cc.lex_include_stk) {
    const uint64_t args[]{reinterpret_cast<uintptr_t>(file->full_name),
                          uint64_t(file->line_num)};
    if (SYS_RUN_LEVEL & RLF_ADAM_SERVER)
      FixSetCpp(file->full_name, file->line_num);
    if (IsRawCpp())
      PrintCpp("%s,%d ", 2, args);
    else {
      PutFileLinkCpp(file->full_name, nullptr, file->line_num, false);
      AdamErrCpp("%s,%d\n", 2, args);
      PutS(" ");
    }
    LexPutLine(*file, file->line_start);
  }
}

extern "C" void LexPutPosCpp(const CCmpCtrl &cc)
{
  LexPutPos(cc);
}

void LexWarn(CCmpCtrl &cc, const char *message)
{
  if (message)
    PrintWarnCpp(message, 0, nullptr, nullptr);
  if (const auto *fun = cc.htc.fun; fun && fun->cls.sym.src_link) {
    const auto &symbol = fun->cls.sym;
    const uint64_t name = reinterpret_cast<uintptr_t>(symbol.hash.str);
    const uint64_t link = reinterpret_cast<uintptr_t>(symbol.src_link);
    PrintCpp("in fun '%s'.\n", 1, &name);
    if (IsRawCpp())
      PrintCpp("%s\n", 1, &link);
    else {
      PrintCpp("$LK,\"%s\"$\n", 1, &link);
      AdamErrCpp("%s\n", 1, &link);
    }
  } else
    LexPutPos(cc);
  cc.warning_cnt++;
}

extern "C" void LexWarnCpp(CCmpCtrl &cc, const char *message)
{
  LexWarn(cc, message);
}

void ParenWarning(CCmpCtrl &cc)
{
  if ((cc.opts & OPTF_WARN_PAREN) &&
      !(cc.lex_include_stk->flags & LFSF_DEFINE))
    LexWarn(cc, "Unnecessary parenthesis ");
}

void LexExceptReport(const CCmpCtrl &cc, const char *message)
{
  if (!(SYS_RUN_LEVEL & RLF_ADAM_SERVER))
    PutS("Note: Still in boot phase.\n");
  const uint64_t args[]{reinterpret_cast<uintptr_t>(CurrentTask()),
                        reinterpret_cast<uintptr_t>(message)};
  if (message)
    PrintErrCpp("%s", 1, args + 1, nullptr);
  if (!IsRawCpp())
    AdamErrCpp("Task:%08X %s\n", 2, args);
  LexPutPos(cc);
}

extern "C" [[noreturn]] void LexExceptCpp(CCmpCtrl &cc, const char *message)
{
  LexExceptReport(cc, message);
  cc.error_cnt++;
  RaiseHolyC(COMPILER_ERROR);
}

extern "C" [[noreturn]] void UndefinedExternCpp(uint64_t caller)
{
  PrintErrCpp("Undefined Extern\nat %P\n", 1, &caller, nullptr);
  RaiseHolyC(0x7478456665646E55); // UndefExt
}

void UnusedExternWarning(CCmpCtrl &cc, const CHashClass &cls)
{
  const uint64_t arg = reinterpret_cast<uintptr_t>(cls.sym.hash.str);
  PrintWarnCpp("Unused extern '%s'\n", 1, &arg, nullptr);
  cc.warning_cnt++;
}

void NarrowRegWarning(const CCmpCtrl &cc,const CMemberLst &member,const CHashFun &fun)
{
  const auto *file=cc.lex_include_stk;
  const auto &type=member.member_class->sym.hash;
  if (!file || !(type.type&HTT_INTERNAL_TYPE) || !type.str ||
      !StrCmpCpp(reinterpret_cast<const uint8_t *>(type.str),
                 reinterpret_cast<const uint8_t *>("Bool")))
    return;
  const uint64_t args[]={reinterpret_cast<uintptr_t>(file->full_name),
                         uint64_t(file->line_num),
                         reinterpret_cast<uintptr_t>(member.str),
                         reinterpret_cast<uintptr_t>(fun.cls.sym.hash.str)};
  PrintWarnCpp("Using 64-bit reg var.\n $LK,\"FL:%s,%d\"$ '%s' in '%s'\n",4,args,nullptr);
}

static void COCTraceHeader(unsigned pass)
{
  const uint64_t arg=pass;
  PrintCpp("$IV,1$Pass %d:$IV,0$\n",1,&arg);
}

static void ICPut(const CIntermediateCode &node,unsigned pass)
{
  const uint64_t args[]{reinterpret_cast<uintptr_t>(ICName(node.code)),node.data,
                        node.type,reinterpret_cast<uintptr_t>("ST_RAW_TYPES")};
  if (node.type==RT_AGGREGATE)
    PrintCpp("%15ts %016X aggregate",2,args);
  else
    PrintCpp("%15ts %016X %Z",4,args);
  if (pass>=3 && node.local_reg) {
    const uint64_t reg[]{node.local_reg,reinterpret_cast<uintptr_t>("ST_U64_REGS")};
    PrintCpp(" $PURPLE$REG:$FG$%Z",2,reg);
  }
  if (pass>=4 && node.address.valid) {
    const uint64_t disp=uint64_t(node.address.disp);
    PrintCpp(" $PURPLE$DISP:$FG$%X",1,&disp);
  }
  if (pass>=5 && node.rhs.kind==COptRhsKind::Imm32) {
    const uint64_t immediate=uint64_t(node.rhs.disp);
    PrintCpp(" $PURPLE$ARG2:$FG$IMM #%X",1,&immediate);
  } else if (pass>=5 && node.rhs.kind==COptRhsKind::Reg) {
    const uint64_t reg[]{node.rhs.reg,reinterpret_cast<uintptr_t>("ST_U64_REGS")};
    PrintCpp(node.rhs.from_left?" $PURPLE$ARG1:$FG$REG %Z":" $PURPLE$ARG2:$FG$REG %Z",2,reg);
  } else if (pass>=5 && node.rhs.kind==COptRhsKind::Memory && node.rhs.reg==CMEM_RIP) {
    const uint64_t disp=uint64_t(node.rhs.disp);
    PrintCpp(" $PURPLE$ARG1:$FG$%X[RIP]",1,&disp);
  } else if (pass>=5 && node.rhs.kind==COptRhsKind::Memory) {
    const auto &rhs=node.rhs;
    const auto regs=reinterpret_cast<uintptr_t>("ST_U64_REGS");
    const uint64_t base[]{uint64_t(rhs.disp),rhs.reg,regs};
    PrintCpp(rhs.from_left?" $PURPLE$ARG1:$FG$%X[%Z":" $PURPLE$ARG2:$FG$%X[%Z",3,base);
    if (rhs.index!=16) {
      const uint64_t index[]{rhs.index,regs,1U<<rhs.shift};
      PrintCpp("+%Z*%u",3,index);
    }
    PutS("]");
  }
  if (pass>=6 && node.stack_reg)
    PutS(" $PURPLE$STK:$FG$R9");
  PutS("\n");
}

void COCTracePass(const CCodeCtrl &coc,unsigned pass)
{
  COCTraceHeader(pass);
  for (uint32_t i=0;i<coc.Count();i++)
    if (coc.code[i].trace)
      ICPut(coc.code[i],pass);
}

void COCTraceCode(unsigned pass,const CICTraceSpan *spans,size_t count,
                  const uint8_t *image)
{
  COCTraceHeader(pass);
  PutS("$BK,1$$LTRED$$IV,1$This code gets merged together and patched.\n"
       "$FG$$IV,0$$BK,0$");
  for (size_t i=0;i<count;i++) {
    const auto &span=spans[i];
    ICPut(*span.node,pass);
    if (image) {
      PutS("$RED$");
      TraceCode(image+span.start,span.bytes);
      PutS("$FG$");
    } else {
      const uint64_t args[]{span.start,span.bytes};
      PrintCpp("%08X %d bytes\n",2,args);
    }
  }
}

CTraceImage::~CTraceImage()
{
  if (image)
    Free(image);
}

bool CTraceImage::Reserve(size_t bytes)
{
  if (failed || bytes>INT32_MAX) {
    failed=true;
    return false;
  }
  size_t size=capacity ? capacity*2 : 256;
  if (size>INT32_MAX)
    size=INT32_MAX;
  if (size<bytes)
    size=bytes;
  auto *next=MAlloc(size,CurrentTask()->data_heap);
  if (!next) {
    failed=true;
    return false;
  }
  if (capacity)
    MemCpy(next,image,capacity);
  Free(image);
  image=next;
  capacity=size;
  return true;
}

void CTraceImage::Copy(size_t offset,const uint8_t *src,size_t bytes)
{
  if (offset>INT32_MAX || bytes>INT32_MAX-offset) {
    failed=true;
    return;
  }
  if (bytes && (offset+bytes<=capacity || Reserve(offset+bytes)))
    MemCpy(image+offset,src,bytes);
}
