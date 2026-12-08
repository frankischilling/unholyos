#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"

extern "C" void PrintErrCpp(const char *fmt, int64_t argc, const uint64_t *argv,
                            const uintptr_t *frame);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" char *DirCurCpp(const CTask *task, void *mem_task);
extern "C" char *DirFileCpp(const char *dirname, const char *name,
                            const char *extension);

static void LexPointToken(CCmpCtrl &cc, int64_t token, const char *message)
{
  if (cc.token!=token)
    LexExceptCpp(cc, message);
  Lex(cc);
}

extern "C" CD2I32 *LexD2I32Cpp(CCmpCtrl &cc, CD2I32 *point)
{
  LexPointToken(cc, '(', "Expecting '(' at ");
  point->x=LexExpressionI64Cpp(cc);
  LexPointToken(cc, ',', "Expecting ',' at ");
  point->y=LexExpressionI64Cpp(cc);
  LexPointToken(cc, ')', "Expecting ')' at ");
  return point;
}

extern "C" CD3I32 *LexD3I32Cpp(CCmpCtrl &cc, CD3I32 *point)
{
  LexPointToken(cc, '(', "Expecting '(' at ");
  point->x=LexExpressionI64Cpp(cc);
  LexPointToken(cc, ',', "Expecting ',' at ");
  point->y=LexExpressionI64Cpp(cc);
  LexPointToken(cc, ',', "Expecting ',' at ");
  point->z=LexExpressionI64Cpp(cc);
  LexPointToken(cc, ')', "Expecting ')' at ");
  return point;
}

extern "C" uint64_t GetOptionCpp(int64_t num)
{
  auto *task = CurrentTask();
  auto *cc = task->last_cc;
  if (cc == reinterpret_cast<CCmpCtrl *>(&task->next_cc) || uint64_t(num) >= 64)
    return false;
  return (uint64_t(cc->opts) >> num) & 1;
}

extern "C" uint64_t OptionCpp(int64_t num, uint8_t val)
{
  auto *task = CurrentTask();
  auto *cc = task->last_cc;
  if (cc == reinterpret_cast<CCmpCtrl *>(&task->next_cc) || uint64_t(num) >= 64)
    return false;
  const uint64_t bit = uint64_t{1} << num;
  const bool old = cc->opts & bit;
  cc->opts = val ? uint64_t(cc->opts) | bit : uint64_t(cc->opts) & ~bit;
  return old;
}

extern "C" uint64_t TraceCpp(uint8_t val)
{
  return OptionCpp(OPTf_TRACE,val);
}

extern "C" int64_t PassTraceCpp(int64_t mask)
{
  auto *task=CurrentTask();
  auto *cc=task->last_cc;
  if (cc==reinterpret_cast<CCmpCtrl *>(&task->next_cc))
    return 0;
  const auto old=cc->pass_trace;
  if (mask)
    cc->saved_pass_trace=mask;
  cc->pass_trace=mask;
  return old;
}

extern "C" uint64_t EchoCpp(uint8_t val)
{
  return OptionCpp(OPTf_ECHO,val);
}

char *CmdLinePmt()
{
  auto *task = CurrentTask();
  if (task->new_answer) {
    uint64_t args[3]{};
    MemCpy(args, &task->answer_time, sizeof(task->answer_time));
    args[1] = args[2] = task->answer;
    if (task->answer_type == RT_F64)
      PrintCpp("%8.6fs ansf=%15.7g\n", 2, args);
    else if ((task->answer_type & ~1) != (RT_U0 & ~1))
      PrintCpp("%8.6fs ans=0x%08X=%d\n", 3, args);
    else {
      PrintCpp("%8.6fs\n", 1, args);
      task->answer = 0;
    }
    task->new_answer = false;
  }
  if (auto *path = DirCurCpp(task, task)) {
    PutS(path);
    Free(path);
  }
  PutS(">");
  if (IsDbgModeCpp() && IsRawCpp())
    RawDrCpp(task);

  __atomic_fetch_or(&task->task_flags,TASKF_CMD_LINE_PMT,__ATOMIC_SEQ_CST);
  auto *st = GetStrCpp(nullptr, nullptr, GSF_SHIFT_ESC_EXIT);
  __atomic_fetch_and(&task->task_flags,~TASKF_CMD_LINE_PMT,__ATOMIC_SEQ_CST);
  if (!st)
    return nullptr;
  size_t len = StrLen(st);
  auto *res = reinterpret_cast<char *>(MAlloc(len + 3, task->data_heap));
  if (res) {
    MemCpy(res,st,len+1);
    while (len) {
      const auto ch=static_cast<uint8_t>(res[len-1]);
      if (!(char_bmp_white_space[ch/32] & (uint32_t{1} << (ch%32))))
        break;
      --len;
    }
    if (len && res[len - 1] == ';')
      res[len++] = ';'; // Lex reads one token ahead.
    res[len++] = '\n';
    res[len] = 0;
  }
  Free(st);
  return res;
}

extern "C" void StreamPrintCpp(const char *fmt, int64_t argc,
                               const uint64_t *argv, const uintptr_t *frame)
{
  auto *task = CurrentTask();
  auto *cc = task->last_cc;
  if (cc == reinterpret_cast<CCmpCtrl *>(&task->next_cc) ||
      cc->last_stream_blk ==
          reinterpret_cast<CStreamBlk *>(&cc->next_stream_blk)) {
    PrintErrCpp("No exe{} blk\n", 0, nullptr, frame);
    return;
  }
  auto &stream = *cc->last_stream_blk;
  auto *text = StrPrintJoin(nullptr, fmt, argc, argv);
  if (!text) {
    stream.error = true;
    return;
  }
  if (!stream.body) {
    stream.body = text;
    return;
  }
  size_t prefix = StrLen(stream.body), suffix = StrLen(text) + 1;
  auto *body =
      suffix <= SIZE_MAX - prefix
          ? reinterpret_cast<char *>(MAlloc(prefix + suffix, task->data_heap))
          : nullptr;
  if (body) {
    MemCpy(body, stream.body, prefix);
    MemCpy(body + prefix, text, suffix);
    Free(stream.body);
    stream.body = body;
  } else
    stream.error = true;
  Free(text);
}

extern "C" void StreamDirCpp()
{
  auto *task = CurrentTask();
  auto *cc = task->last_cc;
  if (cc == reinterpret_cast<CCmpCtrl *>(&task->next_cc))
    return;
  auto *file = cc->lex_include_stk;
  while (file && (file->flags & LFSF_DEFINE))
    file = file->next;
  if (file && file->full_name) {
    if (auto *dirname = DirFileCpp(file->full_name, nullptr, nullptr)) {
      uint64_t arg = reinterpret_cast<uintptr_t>(dirname);
      StreamPrintCpp("\"%s\"", 1, &arg, nullptr);
      Free(dirname);
    }
  }
}
