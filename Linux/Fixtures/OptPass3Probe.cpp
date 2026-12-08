#include "../../Compiler/CompilerA.hpp"

#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
unsigned checks;

void Check(bool result,const char *name)
{
  if (!result)
    throw std::runtime_error(name);
  ++checks;
}

struct CProbe
{
  CHashClass i64{},u8{},f64{},ptr{},aggregate{};
  CHashFun fun{};
  CMemberLst members[12]{};
  unsigned used=0;
  std::vector<CIntermediateCode> code;
  COptRegPlan plan;

  CProbe()
  {
    i64.flags=u8.flags=f64.flags=CF_INTERNAL_TYPE;
    i64.raw_type=ptr.raw_type=RT_I64;
    u8.raw_type=RT_U8;
    f64.raw_type=RT_F64;
    i64.size=ptr.size=f64.size=aggregate.size=8;
    u8.size=1;
    ptr.ptr_stars_cnt=1;
    fun.cls.size=-96;
    fun.arg_cnt=2;
  }

  CMemberLst &Member(CHashClass &cls,int64_t offset,int8_t reg=REG_UNDEF)
  {
    auto &m=members[used];
    m.member_class=&cls;
    m.reg=reg;
    m.offset=offset;
    m.size=cls.size;
    m.dim.cnt=m.dim.total_cnt=1;
    if (!used)
      fun.cls.member_lst_and_root=&m;
    else
      members[used-1].next=&m;
    ++used;
    return m;
  }

  uint32_t Add(CICode op,CRawType type,uint32_t left=NO_IC,
               uint32_t right=NO_IC,uint64_t data=0)
  {
    code.push_back({data,left,right,op,type,false,false,true});
    return code.size()-1;
  }

  uint32_t Address(const CMemberLst &m)
  {
    return Add(IC_RBP,RT_I64,NO_IC,NO_IC,m.offset);
  }

  uint32_t Access(const CMemberLst &m,CHashClass *cls=nullptr)
  {
    if (!cls) cls=m.member_class;
    auto a=Address(m);
    auto i=Add(IC_DEREF,ClassRawType(*cls),a);
    code[i].cls=cls;
    return i;
  }

  void Run(bool no_reg_var=false,bool aot=false,
           COptPreservesFrame preserves_frame=nullptr)
  {
    OptPass3(code.data(),code.size(),fun,plan,no_reg_var,aot,preserves_frame);
  }

  bool Promoted(const CMemberLst &m) const
  {
    return m.reg>=0 && m.reg<16 && (fun.used_reg_mask&(1U<<m.reg));
  }
};

void AllocationProbe()
{
  CProbe p;
  auto &arg=p.Member(p.i64,16,REG_ALLOC);
  auto &cold=p.Member(p.i64,24,REG_NONE);
  auto &hot=p.Member(p.i64,-8,REG_ALLOC);
  auto &ptr=p.Member(p.ptr,-16,REG_ALLOC);
  auto &fixed=p.Member(p.i64,-24,15);
  auto &other=p.Member(p.i64,-32);
  auto a=p.Access(arg),h=p.Access(hot),d=p.Access(ptr),f=p.Access(fixed);
  p.Access(cold);
  for (int i=0;i<3;i++) p.Access(hot);
  for (int i=0;i<2;i++) p.Access(other);
  // The call's right field is an arity; the string's fields are sizes.
  p.Add(IC_CALL,RT_I64,NO_IC,p.code[a].left);
  p.Add(IC_STR_CONST,RT_I64,p.code[h].left,p.code[d].left);
  p.Run();
  Check(p.plan.count==5 && p.fun.used_reg_mask==0x8CC0,"five real registers");
  Check(p.Promoted(arg) && p.Promoted(hot) && arg.reg!=hot.reg,
        "distinct argument and local registers");
  Check(hot.reg==6 && p.Promoted(ptr) && ptr.reg==10,
        "general registers in reference order");
  Check(p.Promoted(fixed) && fixed.reg==15,"explicit register priority");
  Check(cold.reg==REG_NONE && p.Promoted(other),"noreg and remaining candidate");
  Check(p.code[a].local_reg==arg.reg && p.code[h].local_reg==hot.reg &&
        p.code[d].local_reg==ptr.reg && p.code[f].local_reg==fixed.reg,
        "register operand tags");
}

void PressureProbe()
{
  CProbe p;
  auto &ptr=p.Member(p.ptr,-8);
  p.Access(ptr);
  for (int i=2;i<=7;i++) {
    auto &word=p.Member(p.i64,-8*i);
    p.Access(word);
  }
  p.Run();
  Check(p.plan.count==7 && p.fun.used_reg_mask==0x7CC0 && ptr.reg==6,
        "pressure uses the nonpointer registers first");
}

void AliasProbe()
{
  CProbe p;
  auto &escaped=p.Member(p.i64,-8,REG_ALLOC);
  auto &alias=p.Member(p.i64,-16,REG_ALLOC);
  auto &narrow=p.Member(p.u8,-24,REG_ALLOC);
  auto &fp=p.Member(p.f64,-32,REG_ALLOC);
  auto &object=p.Member(p.aggregate,-40,REG_ALLOC);
  auto &array=p.Member(p.i64,-48,REG_ALLOC);
  CArrayDim dim{};
  array.dim.next=&dim;
  auto &unsupported=p.Member(p.i64,-56,0);
  auto &static_var=p.Member(p.i64,-64,REG_ALLOC);
  static_var.flags|=MLF_STATIC;
  auto e=p.Access(escaped),a=p.Access(alias);
  p.Add(IC_HOLYC_TYPECAST,RT_I64,p.code[e].left);
  p.Access(alias,&p.u8);
  p.Access(narrow);
  p.Access(fp);
  p.Access(object);
  p.Access(array);
  p.Access(unsupported);
  p.Access(static_var);
  p.Run();
  Check(!p.plan.count && !p.fun.used_reg_mask,"unsafe and incompatible slots excluded");
  Check(!p.code[e].local_reg && !p.code[a].local_reg,"escaped and reinterpreted slots stay memory");
  Check(unsupported.reg==REG_NONE,"unsupported named register reports fallback");
}

void NarrowArgumentProbe()
{
  CProbe p;
  auto &arg=p.Member(p.u8,16,REG_ALLOC);
  arg.size=8;
  auto i=p.Access(arg);
  p.Run();
  Check(p.plan.count==1 && p.Promoted(arg) && p.code[i].local_reg==arg.reg,
        "a narrow parameter with a word-sized ABI slot can get a register");
  Check(p.plan.regs[0].home_offset==16 && !p.plan.shadow_bytes,
        "narrow parameter keeps its word-sized argument slot");
}

void FrameExposureProbe()
{
  for (const auto &[offset,escape]:{std::pair{0,false},std::pair{4,false},
                                  std::pair{0,true},std::pair{4,true}}) {
    CProbe p;
    auto &full=p.Member(p.i64,-8,REG_ALLOC);
    auto &other=p.Member(p.i64,-16,REG_ALLOC);
    auto f=p.Access(full),o=p.Access(other);
    auto base=p.Add(IC_HOLYC_TYPECAST,RT_I64,p.Address(full));
    auto view=offset?p.Add(IC_ADD_CONST,RT_I64,base,NO_IC,offset):base;
    auto byte=p.Add(IC_DEREF,RT_U8,view);
    p.code[byte].cls=&p.u8;
    if (escape)
      p.Add(IC_RETURN_VAL,RT_I64,view);
    p.Run();
    Check(!p.code[f].local_reg && !p.code[byte].local_reg,
          "a member with a byte view keeps its whole stack slot");
    Check(bool(p.code[o].local_reg)==!escape && p.plan.frame_observable==escape,
          "a bounded view only blocks other locals if its address escapes");
  }
  {
    CProbe p;
    auto &word=p.Member(p.i64,-8,REG_ALLOC);
    auto direct=p.Access(word);
    auto address=p.Add(IC_HOLYC_TYPECAST,RT_I64,p.Address(word));
    auto indirect=p.Add(IC_DEREF,RT_I64,address);
    p.code[indirect].cls=&p.i64;
    p.Run();
    Check(p.plan.frame_observable && !p.code[direct].local_reg &&
          !p.code[indirect].local_reg,"taking the full slot address keeps the memory operand");
  }
  {
    CProbe p;
    auto &anchor=p.Member(p.i64,-8,REG_NONE);
    auto &target=p.Member(p.i64,-16,REG_ALLOC);
    p.Access(anchor);
    auto t=p.Access(target);
    auto base=p.Add(IC_HOLYC_TYPECAST,RT_I64,p.Address(anchor));
    auto delta=p.Add(IC_IMM_I64,RT_I64,NO_IC,NO_IC,uint64_t(-8));
    auto addr=p.Add(IC_ADD_CONST,RT_I64,base,delta,uint64_t(-8));
    auto slot=p.Add(IC_DEREF,RT_I64,addr);
    p.code[slot].cls=&p.i64;
    auto value=p.Add(IC_IMM_I64,RT_I64,NO_IC,NO_IC,9);
    p.Add(IC_ASSIGN,RT_I64,slot,value);
    p.Access(target);
    p.Run();
    Check(!p.plan.count && !p.fun.used_reg_mask && !p.code[t].local_reg,
          "noreg frame escape can alias a different candidate");
  }
  {
    CProbe p;
    auto &target=p.Member(p.i64,-8,REG_ALLOC);
    auto &narrow=p.Member(p.u8,-9,REG_ALLOC);
    auto &fp=p.Member(p.f64,-24,REG_ALLOC);
    auto t=p.Access(target),n=p.Access(narrow),f=p.Access(fp);
    p.Run();
    Check(p.plan.count==2 && p.Promoted(target) && p.code[t].local_reg &&
          p.Promoted(narrow) && p.code[n].local_reg,
          "word and narrow integers can share register allocation");
    Check(!p.Promoted(fp) && !p.code[f].local_reg,
          "floating slots still use memory");
    const auto &word=p.plan.regs[0].m==&target?p.plan.regs[0]:p.plan.regs[1];
    const auto &small=p.plan.regs[0].m==&narrow?p.plan.regs[0]:p.plan.regs[1];
    Check(word.offset==-8 && word.home_offset==word.offset,"word spill uses its frame slot");
    Check(small.offset==-9 && small.home_offset==-104 && p.plan.shadow_bytes==8,
          "narrow spill keeps its whole register outside the original frame");
  }
  for (bool narrow:{false,true}) {
    CProbe p;
    auto &target=p.Member(p.i64,-8,REG_ALLOC);
    auto &other=p.Member(p.i64,-16,REG_NONE);
    auto t=p.Access(target);
    auto view=p.Access(other,narrow?&p.u8:&p.f64);
    p.Run();
    Check(!p.code[view].local_reg && bool(p.code[t].local_reg)==narrow &&
          p.plan.frame_observable==!narrow,
          "a narrow first-byte alias leaves unrelated locals eligible");
  }
  {
    CProbe p;
    auto &target=p.Member(p.i64,-8,REG_ALLOC);
    auto t=p.Access(target);
    auto addr=p.Add(IC_RBP,RT_I64,NO_IC,NO_IC,uint64_t(-32));
    auto load=p.Add(IC_DEREF,RT_I64,addr);
    p.code[load].cls=&p.i64;
    p.Run();
    Check(!p.plan.count && !p.code[t].local_reg,
          "unmodeled frame slot invalidates allocation");
  }
  {
    CProbe p;
    auto &target=p.Member(p.i64,-8,REG_ALLOC);
    auto &other=p.Member(p.i64,-16,REG_NONE);
    auto t=p.Access(target);
    auto zero=p.Add(IC_IMM_I64,RT_I64);
    p.Add(IC_ADD,RT_I64,zero,p.Address(other));
    p.Run();
    Check(!p.plan.count && !p.code[t].local_reg,
          "right operand frame address escape");
  }
  {
    CProbe p;
    auto &target=p.Member(p.i64,-8,REG_ALLOC);
    auto &other=p.Member(p.i64,-16,REG_NONE);
    auto t=p.Access(target);
    auto call=p.Add(IC_CALL_INDIRECT,RT_I64,NO_IC,0);
    p.code[call].call_target=p.Address(other);
    p.Run();
    Check(!p.plan.count && !p.code[t].local_reg,
          "indirect call target frame address escape");
  }
}

void ContextProbe()
{
  CHashFun sys_try{},restore{},ordinary{};
  CHashExport external{};
  sys_try.cls.flags=FF__EXTERN;
  sys_try.cls.sym.hash.str="SysTry";
  restore.cls.flags=CF_EXTERN;
  restore.cls.sym.hash.type=HTT_FUN|HTF_IMPORT;
  restore.cls.sym.hash.str="ResumeTask";
  restore.cls.sym.import_name="_TASK_CONTEXT_RESTORE";
  ordinary.cls.sym.hash.str="SysTry";
  CHashFun alias{};
  alias.cls.flags=FF__EXTERN;
  alias.cls.sym.hash.str="ResumeAlias";
  external.sym.hash.str="_TASK_CONTEXT_RESTORE";
  alias.ext_lst=&external;
  for (auto *callee:{&sys_try,&restore,&alias}) {
    CProbe p;
    auto &target=p.Member(p.i64,-8,REG_ALLOC);
    auto t=p.Access(target);
    p.Add(IC_CALL,RT_I64,NO_IC,0,reinterpret_cast<uintptr_t>(callee));
    p.Run();
    Check(!p.plan.count && !p.code[t].local_reg,
          "known low-level context transfer disables allocation");
  }
  {
    CProbe p;
    auto &target=p.Member(p.i64,-8,REG_ALLOC);
    auto t=p.Access(target);
    p.Add(IC_ADDR,RT_I64,NO_IC,NO_IC,reinterpret_cast<uintptr_t>(&sys_try));
    p.Run();
    Check(!p.plan.count && !p.code[t].local_reg,
          "known context transfer function address disables allocation");
  }
  {
    CProbe p;
    auto &target=p.Member(p.i64,-8,REG_ALLOC);
    auto t=p.Access(target);
    p.Add(IC_CALL,RT_I64,NO_IC,0,reinterpret_cast<uintptr_t>(&ordinary));
    p.Run();
    Check(p.plan.count==1 && p.code[t].local_reg,
          "ordinary local function with same name is not a context import");
  }
}

void ControlProbe()
{
  for (auto op:{IC_CALL_TRY,IC_CATCH_ENTRY,IC_SUB_CALL,
               IC_SUB_ENTRY,IC_RET,IC_GET_LABEL,IC_GET_RFLAGS}) {
    CProbe p;
    auto &m=p.Member(p.i64,-8,15);
    auto i=p.Access(m);
    p.Add(op,RT_U0);
    p.Run();
    Check(!p.plan.count && m.reg==REG_NONE && !p.code[i].local_reg,
          "opaque or special control-flow fallback");
  }
  CProbe p;
  p.fun.cls.flags=FF_DOT_DOT_DOT;
  auto &m=p.Member(p.i64,16,REG_ALLOC);
  auto i=p.Access(m);
  p.Run();
  Check(!p.plan.count && !p.code[i].local_reg,"variadic fallback");
}

void NamedAssemblyProbe()
{
  CProbe p;
  CHashClass bytes=p.ptr;
  auto &ptr=p.Member(p.ptr,-8,6);
  auto &escaped=p.Member(p.i64,-16,7);
  auto &other=p.Member(p.i64,-24,REG_ALLOC);
  auto typed=p.Access(ptr,&bytes);
  auto escape=p.Access(escaped);
  auto automatic=p.Access(other);
  p.Add(IC_HOLYC_TYPECAST,RT_I64,p.Address(escaped));
  p.Add(IC_ASM,RT_U0);
  for (int8_t reg=10;reg<16;reg++)
    p.Member(p.i64,-32-8*(reg-10),reg);
  p.Run(true);
  Check(p.plan.count==7 && p.fun.used_reg_mask==0xFC40,
        "typed pointer and assembly-only named registers");
  Check(p.code[typed].local_reg==6 && !p.code[escape].local_reg &&
        !p.code[automatic].local_reg,"only the addressed named local falls back");
}

void CallFrameProbe()
{
  CDbgInfo dbg{};
  CProbe leaf;
  leaf.Run();
  uint8_t exe{};
  leaf.fun.exe_addr=&exe;
  leaf.fun.cls.sym.dbg_info=&dbg;
  CProbe caller;
  auto direct=caller.Add(IC_CALL,RT_I64,NO_IC,0,
                         reinterpret_cast<uintptr_t>(&leaf.fun));
  caller.Run();
  Check(!caller.plan.frame_observable &&
        !(caller.code[direct].call_frame_mask&0xFCC0) &&
        !(caller.fun.clobbered_reg_mask&0xFCC0),
        "direct generated call preserves all local registers");
  caller.Add(IC_CALL_INDIRECT,RT_I64,NO_IC,0,
             reinterpret_cast<uintptr_t>(&leaf.fun));
  caller.Run();
  Check((caller.fun.clobbered_reg_mask&0xFCC0)==0xFCC0,
        "indirect call makes a generated callee opaque");

  leaf.Add(IC_GET_RBP,RT_I64);
  leaf.Run();
  Check(leaf.plan.frame_observable,"raw frame access exposes register homes");
  caller.Run();
  Check((caller.code[direct].call_frame_mask&0xFCC0)==0xFCC0,
        "direct call synchronizes homes for a frame observer");
}

void NativeRandCallProbe()
{
  static uint8_t rand_entry;
  const auto preserves_frame=[](const uint8_t *entry) {return entry==&rand_entry;};
  CHashFun rng{};
  rng.cls.flags=FF__EXTERN;
  rng.cls.sym.hash.str="RandU16";
  rng.exe_addr=&rand_entry;
  CProbe caller;
  const auto call=caller.Add(IC_CALL,RT_U16,NO_IC,0,reinterpret_cast<uintptr_t>(&rng));
  caller.Run();
  Check(caller.code[call].call_frame_mask==OPT_LOCAL_REGS,
        "the standalone pass has no native call bindings");
  caller.Run(false,false,preserves_frame);
  Check(!caller.code[call].call_frame_mask && !caller.fun.clobbered_reg_mask,
        "the exact JIT random adapter preserves frame homes");
  caller.Run(false,true,preserves_frame);
  Check(caller.code[call].call_frame_mask==OPT_LOCAL_REGS,
        "an AOT import can resolve to another entry");
  rng.cls.flags|=CF_EXTERN;
  caller.Run(false,false,preserves_frame);
  Check(caller.code[call].call_frame_mask==OPT_LOCAL_REGS,
        "a writable JIT call slot keeps its frame mask");
  rng.cls.flags&=~CF_EXTERN;
  uint8_t other;
  rng.exe_addr=&other;
  caller.Run(false,false,preserves_frame);
  Check(caller.code[call].call_frame_mask==OPT_LOCAL_REGS,
        "the symbol name alone does not establish the adapter contract");
}

void RecursiveCallFrameProbe()
{
  CProbe recursive,leaf;
  recursive.fun.cls.flags=CF_EXTERN;
  leaf.fun.cls.flags=CF_EXTERN;
  const auto self=recursive.Add(IC_CALL,RT_I64,NO_IC,0,
                                reinterpret_cast<uintptr_t>(&recursive.fun));
  recursive.Run();
  Check(recursive.code[self].call_frame_mask==0xFCC0,
        "the unresolved JIT slot retains its conservative mask");
  recursive.Run(false,true);
  Check(!recursive.code[self].call_frame_mask &&
        !(recursive.fun.clobbered_reg_mask&0xFCC0),
        "a local AOT self-call does not add a clobber");

  const auto forward=recursive.Add(IC_CALL,RT_I64,NO_IC,0,
                                   reinterpret_cast<uintptr_t>(&leaf.fun));
  recursive.Run(false,true);
  Check(recursive.code[forward].call_frame_mask==0xFCC0 &&
        recursive.code[self].call_frame_mask==0xFCC0,
        "a self-call propagates the effects of an unresolved forward call");

  recursive.code.pop_back();
  recursive.Add(IC_GET_RBP,RT_I64);
  recursive.Run(false,true);
  Check(recursive.plan.frame_observable &&
        recursive.code[self].call_frame_mask==0xFCC0,
        "an AOT self-call synchronizes homes when its body reads raw frames");
}
}

int main()
{
  try {
    AllocationProbe();
    PressureProbe();
    AliasProbe();
    NarrowArgumentProbe();
    FrameExposureProbe();
    ContextProbe();
    ControlProbe();
    NamedAssemblyProbe();
    CallFrameProbe();
    NativeRandCallProbe();
    RecursiveCallFrameProbe();
    std::cout<<"OptPass3: "<<checks<<" checks passed\n";
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
