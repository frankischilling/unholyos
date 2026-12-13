#include "../Compiler/CompilerA.hpp"
#include "../Compiler/RuntimeHeaders.hpp"
#include "MakeAdam.hpp"

extern "C" uint64_t RegWriteCpp(const char *path,const char *fmt,int64_t argc,
                                const uint64_t *argv);
extern "C" void ProgressBarsRegTfHC();

extern "C" void ProgressBarsRegTfCpp(const char *path)
{
  if (!path)
    return;
  auto t=tSCpp();
  uint64_t args[PROGRESS_BARS_NUM];
  for (int64_t i=0;i<PROGRESS_BARS_NUM;i++) {
    auto t0=sys_progresses[i].t0;
    args[i]=t0 ? F64SubBits(t,t0) : 0;
  }
  RegWriteCpp(path,
      "progress1_tf=%0.3f;progress2_tf=%0.3f;\n"
      "progress3_tf=%0.3f;progress4_tf=%0.3f;\n",
      PROGRESS_BARS_NUM,args);
}

bool WinRegistryInit(CHashTable *table)
{
  // Win.HC defines winmgr publicly after the private extern in AExts.HC.
  auto *wm = reinterpret_cast<CHashGlblVar *>(
      HashSingleTableFind("winmgr", table, HTT_GLBL_VAR));
  if (!wm || wm->data_addr != reinterpret_cast<uint8_t *>(&winmgr) ||
      wm->size != sizeof(CWinMgrGlbls))
    return false;
  wm->sym.hash.type |= HTF_PUBLIC;

  auto *result=FindType("U0",table),*byte=FindType("U8",table);
  auto *fun=result && byte ? PrsFunNew() : nullptr;
  if (!fun)
    return false;
  auto &hash=fun->cls.sym.hash;
  auto *heap=CurrentTask()->data_heap;
  hash.str=StrNew("ProgressBarsRegTf",heap);
  auto *name=hash.str ? StrNew("path",heap) : nullptr;
  auto *arg=name ? MemberAdd(fun->cls,name,byte[1],16) : nullptr;
  if (!arg) {
    Free(name);
    HashDel(&hash);
    return false;
  }
  arg->flags|=MLF_DFT_AVAILABLE;
  fun->arg_cnt=1;
  fun->cls.flags=FF__EXTERN|FF_RET1;
  fun->return_class=result;
  fun->exe_addr=reinterpret_cast<uint8_t *>(ProgressBarsRegTfHC);
  HashAdd(&hash,table);
  return true;
}
