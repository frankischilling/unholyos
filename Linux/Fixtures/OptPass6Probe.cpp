#include "../../Compiler/CompilerA.UHPP"

#include <iostream>
#include <stdexcept>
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
  std::vector<CIntermediateCode> code;
  CHashFun fun{};

  uint32_t Add(CICode op,CRawType type=RT_I64,uint32_t left=NO_IC,
               uint32_t right=NO_IC,uint64_t data=0)
  {
    code.push_back({data,left,right,op,type,false,false,true});
    return code.size()-1;
  }

  uint32_t Int(uint64_t data=1,CRawType type=RT_I64)
  {
    return Add(IC_IMM_I64,type,NO_IC,NO_IC,data);
  }

  uint32_t Frame(int32_t disp,CRawType type=RT_I64)
  {
    return Add(IC_DEREF,type,Add(IC_RBP,RT_I64,NO_IC,NO_IC,disp));
  }

  uint32_t Binary(CICode op=IC_ADD,CRawType type=RT_I64)
  {
    auto a=Frame(-8,type),b=Frame(-16,type);
    return Add(op,type,a,b);
  }

  void Run(bool with_fun=true)
  {
    OptPass6(code.data(),code.size(),with_fun?&fun:nullptr);
  }

  bool Selected(uint32_t index) const
  {
    return code[index].stack_reg;
  }

  bool Mask() const
  {
    constexpr uint32_t r9=1U<<9;
    return (fun.used_reg_mask&r9) && (fun.clobbered_reg_mask&r9);
  }
};

void SelectionProbe()
{
  constexpr CICode binary[]{
      IC_ADD,IC_SUB,IC_MUL,IC_DIV,IC_MOD,IC_AND,IC_OR,IC_XOR,IC_SHL,IC_SHR,
      IC_EQU_EQU,IC_NOT_EQU,IC_LESS,IC_GREATER_EQU,IC_GREATER,IC_LESS_EQU};
  for (auto op:binary) {
    CProbe p;
    auto node=p.Binary(op);
    p.fun.used_reg_mask=1U<<14;
    p.fun.clobbered_reg_mask=1U<<2;
    p.Run();
    Check(p.Selected(node),"integer binary stack temporary");
    Check(p.Mask() && p.fun.used_reg_mask==((1U<<14)|0x33F) &&
          p.fun.clobbered_reg_mask==0x33F,
          "R9 joins the volatile registers while R14 remains saved");
  }
  CProbe p;
  auto node=p.Binary(IC_XOR,RT_U8);
  p.Run(false);
  Check(p.Selected(node) && !p.Mask(),"standalone narrow integer expression");
}

void FloatPairProbe()
{
  for (auto op:{IC_ADD,IC_SUB,IC_MUL,IC_DIV}) {
    CProbe p;
    auto x=p.Frame(16,RT_F64),y=p.Frame(24,RT_F64);
    auto a=p.Add(IC_SQR,RT_F64,x);
    auto b=p.Add(IC_ABS,RT_F64,y);
    auto pair=p.Add(op,RT_F64,a,b);
    auto nested=p.Add(op,RT_F64,a,pair);
    p.Run();
    Check(p.Selected(pair) && p.Selected(nested) && p.Mask(),
          "computed float pairs need a slot across the right operand");
    OptPass6(p.code.data(),p.code.size(),&p.fun,true);
    Check(!p.Selected(pair) && !p.Selected(nested) && !p.Mask(),
          "disabling register variables clears float slots");
  }
  CProbe p;
  auto x=p.Frame(16,RT_F64);
  auto y=p.Add(IC_ABS,RT_F64,x);
  auto mem=p.Add(IC_SUB,RT_F64,x,y);
  auto literal=p.Add(IC_ADD,RT_F64,y,p.Add(IC_IMM_F64,RT_F64));
  auto cast=p.Add(IC_MUL,RT_F64,p.Add(IC_TO_F64,RT_F64,p.Int()),y);
  p.Run();
  Check(!p.Selected(mem) && !p.Selected(literal) && !p.Selected(cast) && !p.Mask(),
        "folded and converted float operands stay on their existing paths");
}

void BitOperandProbe()
{
  for (auto op:{IC_BT,IC_BTS,IC_BTR,IC_BTC,IC_LBTS,IC_LBTR,IC_LBTC}) {
    CProbe p;
    CHashFun leaf{};
    leaf.clobbered_reg_mask=REGG_CLOBBERED;
    const auto fn=reinterpret_cast<uintptr_t>(&leaf);
    auto bit=p.Add(IC_CALL,RT_I64,NO_IC,0,fn);
    auto ptr=p.Add(IC_CALL,RT_I64,NO_IC,0,fn);
    auto pair=p.Add(op,RT_U8,ptr,bit);
    auto outer=p.Add(IC_ADD,RT_I64,p.Frame(-8),pair);
    p.Run();
    Check(p.Selected(pair) && p.Selected(outer) && p.Mask(),
          "computed bit index and enclosing expression compete for R9");
    p.Run(false);
    Check(p.Selected(pair),"standalone computed bit index");
  }
  CProbe p;
  auto ptr=p.Add(IC_ADD_CONST,RT_I64,p.Frame(-8),NO_IC,16);
  auto bit=p.Add(IC_COM,RT_I64,p.Frame(-16));
  auto folded=p.Add(IC_BTS,RT_U8,ptr,bit);
  p.code[folded].address.valid=true;
  auto literal=p.Add(IC_LBTR,RT_U8,ptr,p.Int(31));
  auto direct=p.Add(IC_BT,RT_U8,p.Frame(-8),bit);
  p.Run();
  Check(!p.Selected(folded) && !p.Selected(literal) && !p.Selected(direct) && !p.Mask(),
        "folded bit addresses and direct operands need no temporary");
}

void LifetimeProbe()
{
  {
    CProbe p;
    auto inner=p.Binary(),rhs=p.Frame(-24);
    auto outer=p.Add(IC_SUB,RT_I64,inner,rhs);
    p.Run();
    Check(p.Selected(inner) && p.Selected(outer),
          "left subtree completes before outer save");
  }
  {
    CProbe p;
    auto lhs=p.Frame(-24),inner=p.Binary();
    auto outer=p.Add(IC_SUB,RT_I64,lhs,inner);
    p.Run();
    Check(p.Selected(inner) && p.Selected(outer),
          "nested RHS candidate uses stack when outer R9 is live");
  }
  {
    CProbe p;
    auto lhs=p.Frame(-24),inner=p.Binary();
    auto unary=p.Add(IC_COM,RT_I64,inner);
    auto outer=p.Add(IC_XOR,RT_I64,lhs,unary);
    p.Run();
    Check(p.Selected(inner) && p.Selected(outer),
          "nested unary descendant shares lowest-slot allocation");
  }
  {
    CProbe p;
    auto lhs=p.Frame(-8),right=p.Frame(-16),imm=p.Int(7);
    auto inner=p.Add(IC_XOR,RT_I64,right,imm);
    p.code[inner].rhs={COptRhsKind::Imm32,7,0};
    auto outer=p.Add(IC_ADD,RT_I64,lhs,inner);
    p.Run();
    Check(!p.Selected(inner) && p.Selected(outer),
          "Pass5-folded RHS needs no temporary");
  }
  {
    CProbe p;
    auto lhs=p.Frame(-8),rhs=p.Binary();
    auto fold=p.Add(IC_ADD_CONST,RT_I64,lhs,rhs,17);
    auto outer=p.Add(IC_XOR,RT_I64,lhs,fold);
    p.Run();
    Check(p.Selected(rhs) && p.Selected(outer),
          "constant operation does not evaluate its retained right index");
  }
}

void AddressProbe()
{
  {
    CProbe p;
    auto lhs=p.Frame(-8),base=p.Frame(16),index=p.Frame(24);
    auto raw=p.Add(IC_ADD,RT_I64,base,index);
    auto load=p.Add(IC_DEREF,RT_I16,raw);
    p.code[load].address={base,index,4,1,true};
    auto outer=p.Add(IC_SUB,RT_I64,lhs,load);
    p.Run();
    Check(p.Selected(raw) && p.Selected(outer),
          "folded address skips raw ADD and executes safe base/index");
  }
  {
    CProbe p;
    auto lhs=p.Frame(-8),base=p.Frame(16),index=p.Binary();
    auto raw=p.Add(IC_ADD,RT_I64,base,index);
    auto load=p.Add(IC_DEREF,RT_I64,raw);
    p.code[load].address={base,index,4,3,true};
    auto outer=p.Add(IC_ADD,RT_I64,lhs,load);
    p.Run();
    Check(p.Selected(index) && p.Selected(outer),
          "folded address index uses stack while outer slot is live");
  }
  {
    CProbe p;
    auto lhs=p.Frame(-8),base=p.Binary(),index=p.Frame(24);
    auto raw=p.Add(IC_ADD,RT_I64,base,index);
    auto load=p.Add(IC_DEREF,RT_I64,raw);
    p.code[load].address={base,index,0,0,true};
    auto outer=p.Add(IC_ADD,RT_I64,lhs,load);
    p.Run();
    Check(p.Selected(base) && p.Selected(outer),
          "folded address base uses stack while outer slot is live");
  }
  {
    CProbe p;
    auto lhs=p.Frame(-8),rhs=p.Frame(-16);
    p.code[rhs].local_reg=14;
    auto outer=p.Add(IC_ADD,RT_I64,lhs,rhs);
    p.Run();
    Check(p.Selected(outer),"promoted nonvolatile register load");
    p.code[rhs].local_reg=9;
    p.Run();
    Check(!p.Selected(outer) && !p.Mask(),
          "rerunning allocation drops an unused temporary");
  }
  for (auto kind:{COptRhsKind::Imm32,COptRhsKind::Reg,COptRhsKind::Memory}) {
    CProbe p;
    auto node=p.Binary();
    p.code[node].rhs={kind,7,14};
    p.Run();
    Check(!p.Selected(node),"already lowered binary stays direct");
  }
}

void SubSwitchProbe()
{
  CProbe p;
  auto before=p.Binary();
  auto label=p.Add(IC_LABEL);
  p.code[label].next=p.Add(IC_SUB_ENTRY);
  auto body=p.Binary();
  auto ret=p.Add(IC_RET);
  auto call=p.Add(IC_SUB_CALL,RT_U0,NO_IC,label);
  auto after=p.Binary();
  p.Run();
  Check(p.Mask() && p.Selected(before) && p.Selected(body) && p.Selected(after),
        "independent R9 lifetimes in the caller and shared switch block");
  p.code[ret].right=label;
  p.Run();
  Check(!p.Selected(body),"a catch return is not a group return");
  p.code[ret].right=NO_IC;
  p.code[label].next=NO_IC;
  p.Run();
  Check(!p.Selected(after),"a group label must lead to the entry marker");
  p.code[call].right=p.code.size();
  p.Run();
  Check(!p.Selected(before),"out-of-bounds group call target");
}

void BarrierProbe()
{
  {
    CProbe p;
    auto first=p.Binary();
    auto pause=p.Add(IC_ASM);
    p.code[pause].asm_reg_safe=true;
    auto last=p.Binary();
    p.Run();
    Check(p.Selected(first) && p.Selected(last) && p.Mask(),
          "temporary registers before and after PAUSE");
  }
  for (auto op:{IC_GET_RFLAGS,IC_SET_RFLAGS,IC_CARRY}) {
    CProbe p;
    auto node=p.Binary();
    p.Add(op,op==IC_SET_RFLAGS?RT_U0:RT_I64,op==IC_SET_RFLAGS?node:NO_IC);
    p.Run();
    Check(p.Selected(node) && p.Mask(),"R9 remains available around flag intrinsics");
  }
  constexpr CICode barriers[]{
      IC_ASM,IC_ASM_ADDR,IC_GET_LABEL,IC_SET_RSP,IC_CALL_TRY,
      IC_CATCH_ENTRY,IC_SUB_CALL,IC_SUB_ENTRY,IC_RET};
  for (auto op:barriers) {
    CProbe p;
    auto node=p.Binary();
    p.Run();
    Check(p.Selected(node) && p.Mask(),"initial temporary selected");
    p.Add(op);
    p.Run();
    Check(!p.Selected(node),"opaque function resets selection");
  }
  for (auto op:{IC_STRLEN,IC_IN_U8,IC_IN_U16,IC_IN_U32}) {
    CProbe p;
    auto lhs=p.Frame(-8),arg=p.Frame(-16);
    auto rhs=p.Add(op,RT_I64,arg);
    auto outer=p.Add(IC_ADD,RT_I64,lhs,rhs);
    p.Run();
    Check(p.Selected(outer) && p.Mask(),"input and length preserve the outer slot");
    p.code[arg].code=IC_ASSIGN;
    p.Run();
    Check(!p.Selected(outer),"check the operand before reserving R9");
  }
  constexpr CICode rhs_barriers[]{
      IC_CALL,IC_CALL_INDIRECT,IC_ASSIGN,IC_ADD_EQU,IC__PP,IC_PP_,
      IC_QUE_REM,IC_FS,IC_GS,IC_ADDR,IC_POWER};
  for (auto op:rhs_barriers) {
    CProbe p;
    auto lhs=p.Frame(-8),a=p.Frame(-16),b=p.Frame(-24);
    auto rhs=p.Add(op,RT_I64,a,b);
    auto outer=p.Add(IC_ADD,RT_I64,lhs,rhs);
    p.Run();
    Check(!p.Selected(outer),"unsafe RHS excluded");
  }
  for (auto op:{IC_DIV,IC_MOD}) {
    CProbe p;
    auto rhs=p.Binary(op);
    auto outer=p.Add(IC_ADD,RT_I64,p.Frame(-24),rhs);
    p.Run();
    Check(p.Selected(outer) && p.Mask(),"live R9 across integer division");
    p.code[p.code[rhs].right].code=IC_POP;
    p.Run();
    Check(!p.Selected(outer),"explicit stack use in a divisor");
  }
  for (auto op:{IC_CALL,IC_CALL_INDIRECT}) {
    CProbe p;
    CHashFun callee{};
    auto lhs=p.Frame(-8),rhs=p.Add(op,RT_I64,NO_IC,0,
                                   reinterpret_cast<uintptr_t>(&callee));
    auto outer=p.Add(IC_ADD,RT_I64,lhs,rhs);
    p.Run();
    Check(p.Selected(outer) && p.Mask(),"returning call spills live R9");
  }
  {
    CProbe p;
    CHashFun callee{};
    callee.cls.flags=CF_EXTERN;
    callee.cls.sym.hash.str=const_cast<char *>("SysTry");
    auto lhs=p.Frame(-8),rhs=p.Add(IC_CALL,RT_I64,NO_IC,0,
                                   reinterpret_cast<uintptr_t>(&callee));
    auto outer=p.Add(IC_ADD,RT_I64,lhs,rhs);
    p.Run();
    Check(!p.Selected(outer),"known context transfer disables R9");
  }
  {
    CProbe p;
    auto lhs=p.Add(IC_CALL),rhs=p.Frame(-8);
    auto outer=p.Add(IC_SUB,RT_I64,lhs,rhs);
    p.Run();
    Check(p.Selected(outer),"left call returns before temporary becomes live");
  }
  {
    CProbe p;
    auto node=p.Binary();
    p.fun.cls.flags|=FF_DOT_DOT_DOT;
    p.Run();
    Check(!p.Selected(node) && !p.Mask(),"missing variadic frame fallback");
  }
  for (bool no_reg_var:{false,true}) {
    CProbe p;
    CHashClass i64{};
    i64.flags=CF_INTERNAL_TYPE;
    i64.raw_type=RT_I64;
    i64.size=8;
    CArrayDim dim{nullptr,127,1};
    CMemberLst argc{},argv{};
    argc.next=&argv;
    argc.member_class=argv.member_class=&i64;
    argc.flags=argv.flags=MLF_DOT_DOT_DOT;
    argc.size=argv.size=8;
    argc.offset=16;
    argv.offset=24;
    argc.dim.total_cnt=1;
    argv.dim.next=&dim;
    argv.dim.total_cnt=127;
    p.fun.cls.flags=FF_DOT_DOT_DOT;
    p.fun.cls.member_lst_and_root=&argc;
    CHashFun callee{};
    auto lhs=p.Frame(16),rhs=p.Add(IC_CALL,RT_I64,NO_IC,0,
                                   reinterpret_cast<uintptr_t>(&callee));
    auto outer=p.Add(IC_ADD,RT_I64,lhs,rhs);
    OptPass6(p.code.data(),p.code.size(),&p.fun,no_reg_var);
    Check(p.Selected(outer)!=no_reg_var && p.Mask(),
          "an unknown callee can overwrite R9 with register allocation disabled");
  }
  {
    CProbe p;
    auto node=p.Binary();
    p.fun.cls.flags|=FF_DOT_DOT_DOT;
    p.fun.used_reg_mask=(1U<<9)|(1U<<14);
    p.fun.clobbered_reg_mask=(1U<<9)|(1U<<2);
    p.Run();
    Check(!p.Selected(node) &&
          p.fun.used_reg_mask==((1U<<14)|0x13F) &&
          p.fun.clobbered_reg_mask==0x13F,
          "fallback retains saved locals and clears stale temporary metadata");
  }
  {
    CProbe p;
    auto f=p.Add(IC_IMM_F64,RT_F64),a=p.Frame(-8);
    auto cast=p.Add(IC_TO_I64,RT_I64,f);
    auto node=p.Add(IC_ADD,RT_I64,a,cast);
    auto mixed=p.Add(IC_ADD,RT_F64,a,f);
    p.Run();
    Check(!p.Selected(node) && !p.Selected(mixed),"floating RHS and result excluded");
  }
  {
    CProbe p;
    auto cmp=p.Binary(IC_LESS);
    p.code[cmp].cmp_link=true;
    auto chain=p.Add(IC_LESS,RT_I64,cmp,p.Frame(-24));
    p.code[chain].chain=true;
    auto logical=p.Binary(IC_AND_AND);
    p.Run();
    Check(!p.Selected(cmp) && !p.Selected(chain) && !p.Selected(logical),
          "comparison chains and direct logical operands need no R9 slot");
  }
  for (auto op:{IC_AND_AND,IC_OR_OR,IC_XOR_XOR}) {
    CProbe p;
    auto a=p.Add(IC_COM,RT_I64,p.Frame(-8));
    auto b=p.Add(IC_NOT,RT_I64,p.Frame(-16));
    auto left=p.Add(op,RT_I64,a,p.Int());
    auto right=p.Add(op,RT_I64,p.Frame(-24),b);
    auto both=p.Add(op,RT_I64,a,b);
    auto outer=p.Add(IC_ADD,RT_I64,a,both);
    p.Run();
    Check(!p.Selected(left) && !p.Selected(right),"one computed logical operand");
    Check(p.Selected(both) && p.Selected(outer) && p.Mask(),"nested logical values");
  }
}

void CallMaskProbe()
{
  CProbe p;
  CHashFun callee{};
  callee.clobbered_reg_mask=REGG_CLOBBERED;
  const auto call=p.Add(IC_CALL,RT_I64,NO_IC,0,reinterpret_cast<uintptr_t>(&callee));
  p.Run();
  Check(p.fun.clobbered_reg_mask==0x13F && !p.Mask(),"known leaf preserves R9");
  callee.clobbered_reg_mask|=REGG_STK_TMP;
  p.Run();
  Check(p.Mask(),"direct call propagates the callee's temporary");
  callee.clobbered_reg_mask=REGG_CLOBBERED;
  callee.cls.flags=CF_EXTERN;
  p.Run();
  Check(p.Mask(),"forward declarations remain conservative");
  callee.cls.flags=FF__EXTERN;
  p.Run();
  Check(p.Mask(),"native entry may use the temporary");
  callee.cls.flags=0;
  callee.cls.sym.hash.type=HTF_IMPORT;
  p.Run();
  Check(p.Mask(),"import is still unresolved");
  callee.cls.sym.hash.type=0;
  p.code[call].code=IC_CALL_INDIRECT;
  p.Run();
  Check(p.Mask(),"a pointer signature cannot certify its target");
  p.code[call].code=IC_ASM;
  p.Run();
  Check(!p.Mask(),"inline instruction bytes do not contribute a compiler temporary");
  p.code[call].asm_reg_safe=true;
  p.Run();
  Check(!p.Mask(),"register-safe assembly leaves the temporary alone");
}

void BoundsProbe()
{
  {
    CProbe p;
    auto a=p.Int(),bad=p.Add(IC_COM,RT_I64,NO_IC);
    auto node=p.Add(IC_ADD,RT_I64,a,bad);
    auto forward=p.Add(IC_ADD,RT_I64,a,NO_IC);
    p.Run();
    Check(!p.Selected(node) && !p.Selected(forward),"invalid operand indices");
  }
  {
    CProbe p;
    auto a=p.Int(),value=a;
    for (unsigned i=0;i<520;i++)
      value=p.Add(IC_COM,RT_I64,value);
    auto node=p.Add(IC_ADD,RT_I64,a,value);
    p.Run();
    Check(!p.Selected(node),"bounded deep operand traversal");
  }
  {
    CProbe p;
    auto a=p.Int(),value=a;
    for (unsigned i=0;i<15;i++) {
      value=p.Add(IC_ADD,RT_I64,value,value);
      p.code[value].rhs={COptRhsKind::Imm32,1,0};
    }
    auto node=p.Add(IC_ADD,RT_I64,a,value);
    p.Run();
    Check(!p.Selected(node),"bounded shared operand DAG traversal");
  }
}
} // namespace

int main()
{
  try {
    SelectionProbe();
    FloatPairProbe();
    BitOperandProbe();
    LifetimeProbe();
    AddressProbe();
    SubSwitchProbe();
    BarrierProbe();
    CallMaskProbe();
    BoundsProbe();
    std::cout<<"OptPass6: "<<checks<<" checks passed\n";
  } catch (const std::exception &e) {
    std::cerr<<"OptPass6: "<<e.what()<<'\n';
    return 1;
  }
  return 0;
}
