#include "../../Compiler/CompilerA.UHPP"

#include <cstdlib>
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

void IntermediateTableProbe()
{
  // FNV-1a of the five fields and zero-terminated names in the 185 rows
  // of Terry A. Davis's Compiler/CInit.HC at c26482bb. Skip padding and pointers.
  uint64_t hash=14695981039346656037ULL;
  auto mix=[&](uint8_t b) {hash=(hash^b)*1099511628211ULL;};
  for (unsigned i=0;i<IC_ICS_NUM;i++) {
    const auto &is=intermediate_code_table[i];
    mix(is.arg_cnt);
    mix(is.res_cnt);
    mix(is.type);
    mix(is.fpop);
    mix(is.not_const);
    const char *name=ICName(CICode(i));
    Check(name && *name,"Intermediate opcode name");
    while (*name)
      mix(*name++);
    mix(0);
    Check((is.type==IST_CMP)==ICIsComparison(CICode(i)),"Comparison group");
  }
  Check(hash==0x1323ce7244e2a129ULL,"Intermediate opcode descriptions");
}

struct CProbe
{
  CHashClass i64{},u8{},f64{},ptr{},aggregate{};
  CHashFun fun{};
  CMemberLst members[24]{};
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

  void Run(bool no_reg_var=false)
  {
    OptPass3(code.data(),code.size(),fun,plan,no_reg_var);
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
  for (unsigned i=1;i<p.plan.count;i++)
    Check(p.plan.regs[i-1].reg<p.plan.regs[i].reg,"save registers in ABI order");
  Check(p.Promoted(arg) && p.Promoted(hot) && arg.reg!=hot.reg,
        "distinct argument and local registers");
  Check(hot.reg==6 && ptr.reg==7 && arg.reg==10 && other.reg==11,
        "equal requested scores follow the middle pivot swap");
  Check(p.Promoted(fixed) && fixed.reg==15,"explicit register priority");
  Check(cold.reg==REG_NONE && p.Promoted(other),"noreg and remaining candidate");
  Check(p.code[a].local_reg==arg.reg && p.code[h].local_reg==hot.reg &&
        p.code[d].local_reg==ptr.reg && p.code[f].local_reg==fixed.reg,
        "register operand tags");
}

void RegisterTableProbe()
{
  CProbe p;
  auto &word = p.Member(p.i64, -8, REG_ALLOC);
  p.Access(word);
  std::swap(cmp.to_reg_vars_map[0], cmp.to_reg_vars_map[1]);
  p.Run();
  std::swap(cmp.to_reg_vars_map[0], cmp.to_reg_vars_map[1]);
  Check(p.Promoted(word) && word.reg == 7,
        "register order follows cmp.to_reg_vars_map");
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
  Check(p.plan.count==7 && p.fun.used_reg_mask==0x7CC0 && ptr.reg==10,
        "pressure uses the nonpointer registers first");
}

void RankProbe()
{
  // Register nibbles from the four source functions in RankProbe.HC.
  constexpr uint64_t expected[]{0xBEF67A,0xEB0FADC76,0xBAFEC6D7,0xBE067A};
  constexpr unsigned counts[]{6,9,8,6};
  for (unsigned kind=0;kind<4;kind++) {
    CProbe p;
    p.fun.arg_cnt=counts[kind];
    for (unsigned i=0;i<p.fun.arg_cnt;i++) {
      auto &m=p.Member(kind==2 && (i&1)?p.ptr:p.i64,16+i*8);
      if (kind!=3 || i!=2)
        p.Access(m);
    }
    p.Run();
    uint64_t regs=0;
    for (unsigned i=0;i<p.used;i++) {
      auto &m=p.members[i];
      regs=regs<<4|(p.Promoted(m)?m.reg:0);
    }
    Check(regs==expected[kind],"equal scores match TempleOS register numbers");
  }
  for (unsigned casts:{0U,1U,2U}) {
    CProbe p;
    auto &m=p.Member(p.ptr,16);
    auto &n=p.Member(p.i64,24);
    auto first=p.Access(m);
    auto addr=p.code[first].left;
    for (unsigned i=0;i<casts;i++) {
      auto alias=p.Add(IC_DEREF,RT_I64,addr);
      p.code[alias].cls=i?&p.ptr:&p.i64;
    }
    p.Access(n);
    p.Run();
    Check(m.reg==7 && n.reg==6,"a second view of one lvalue adds no score");
    for (unsigned i=first;i<=first+casts;i++)
      Check(p.code[i].local_reg==7,"all cast views keep the allocated register");
  }
  for (unsigned n:{16U,17U,24U}) {
    CProbe p;
    p.fun.arg_cnt=n;
    for (unsigned i=0;i<n;i++) {
      auto &m=p.Member(p.i64,16+i*8);
      for (unsigned j=0;j<=i;j++)
        p.Access(m);
    }
    p.Run();
    constexpr int regs[]{12,13,6,7,10,11,14,15};
    Check(p.plan.count==8,"all registers available on either side of the local buffer limit");
    for (unsigned i=0;i<n;i++) {
      auto &m=p.members[n-1-i];
      Check(i<8?m.reg==regs[i]:!p.Promoted(m),"highest scores survive register pressure");
    }
  }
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

void FloatRegisterProbe()
{
  CProbe p;
  auto &named=p.Member(p.f64,16,10);
  auto &requested=p.Member(p.f64,-8,REG_ALLOC);
  auto &ordinary=p.Member(p.f64,-16);
  auto &fixed=p.Member(p.f64,24,REG_NONE);
  const auto x=p.Access(named),y=p.Access(requested);
  const auto bits=p.Access(requested,&p.i64);
  const auto a=p.Access(ordinary),b=p.Access(fixed);
  p.Run();
  Check(p.plan.count==2 && named.reg==10 && p.Promoted(named) &&
        p.code[x].local_reg==10,"named F64 parameter keeps R10");
  Check(p.Promoted(requested) && requested.reg!=10 &&
        p.code[y].local_reg==requested.reg && p.code[bits].local_reg==requested.reg,
        "an explicit reg F64 local and its integer view share a register");
  Check(!p.Promoted(ordinary) && !p.Promoted(fixed) &&
        !p.code[a].local_reg && !p.code[b].local_reg,
        "ordinary and noreg F64 slots stay in memory");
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
  Check(p.plan.regs[0].offset==16,
        "narrow parameter keeps its word-sized argument slot");
}

void CallArgumentProbe()
{
  for (const int offset:{-8,16}) {
    CProbe p;
    auto &slot=p.Member(p.i64,offset,REG_ALLOC);
    auto &keep=p.Member(p.i64,-16,REG_ALLOC);
    auto s=p.Access(slot),k=p.Access(keep);
    auto push=p.Add(IC_PUSH,RT_I64,p.Address(slot));
    p.code[push].runtime=false;
    p.Add(IC_CALL,RT_U0,push,1);
    auto after=p.Access(slot);
    p.Run();
    Check(!p.code[s].local_reg && !p.code[after].local_reg && !p.Promoted(slot),
          "a call can write the addressed member");
    Check(p.plan.count==1 && p.Promoted(keep) && p.code[k].local_reg==keep.reg,
          "keep an unrelated local in a register across the call");
  }
  for (const int delta:{0,8,16}) {
    CProbe p;
    CArrayDim dim{};
    auto &array=p.Member(p.i64,-24);
    array.dim.next=&dim;
    array.size=16;
    auto &keep=p.Member(p.i64,-8);
    auto k=p.Access(keep);
    auto addr=p.Add(IC_HOLYC_TYPECAST,RT_I64,p.Address(array));
    if (delta)
      addr=p.Add(IC_ADD_CONST,RT_I64,addr,NO_IC,delta);
    auto push=p.Add(IC_PUSH,RT_I64,addr);
    p.code[push].runtime=false;
    p.Add(IC_CALL,RT_U0,push,1);
    p.Run();
    Check(bool(p.code[k].local_reg)==!delta,
          "only pass the start of an array without exposing other members");
  }
  CProbe p;
  auto &slot=p.Member(p.i64,-8);
  auto &keep=p.Member(p.i64,-16);
  p.Access(keep);
  p.Add(IC_PUSH,RT_I64,p.Address(slot));
  p.Run();
  Check(!p.plan.count,"explicit Push still exposes the frame");
}

void FrameFieldProbe()
{
  for (const int delta:{-1,1,8,15,16}) {
    CProbe p;
    p.aggregate.size=16;
    auto &slot=p.Member(p.aggregate,-24);
    auto &keep=p.Member(p.i64,-8);
    auto k=p.Access(keep);
    auto addr=p.Add(IC_ADD_CONST,RT_I64,p.Address(slot),NO_IC,delta);
    auto push=p.Add(IC_PUSH,RT_I64,addr);
    p.code[push].runtime=false;
    p.Add(IC_CALL,RT_U0,push,1);
    p.Run();
    Check(bool(p.code[k].local_reg)==(delta>=0 && delta<16) && !p.Promoted(slot),
          "only field addresses inside the original record remain local to it");
  }
  for (const auto op:{IC_QUE_INIT,IC_QUE_INS,IC_QUE_INS_REV,IC_QUE_REM})
    for (int delta:{0,8,9}) {
      CProbe p;
      p.aggregate.size=24;
      auto &head=p.Member(p.aggregate,-32);
      auto &entry=p.Member(p.aggregate,-56);
      auto &keep=p.Member(p.i64,-8);
      auto k=p.Access(keep);
      auto addr=p.Add(IC_ADD_CONST,RT_I64,p.Address(head),NO_IC,delta);
      if (op==IC_QUE_INS || op==IC_QUE_INS_REV)
        p.Add(op,RT_U0,p.Address(entry),addr);
      else
        p.Add(op,RT_U0,addr);
      p.Run();
      Check(bool(p.code[k].local_reg)==(delta<=8),
            "each queue address must have room for both links");
    }
  for (const auto op:{IC_SWAP_U8,IC_SWAP_U16,IC_SWAP_U32,IC_SWAP_I64})
    for (bool fits:{false,true}) {
      CProbe p;
      p.aggregate.size=16;
      auto &slot=p.Member(p.aggregate,-24);
      auto &other=p.Member(p.i64,-32);
      auto &keep=p.Member(p.i64,-8);
      auto k=p.Access(keep),o=p.Access(other);
      int delta=16-(1<<(op-IC_SWAP_U8))+!fits;
      auto addr=p.Add(IC_ADD_CONST,RT_I64,p.Address(slot),NO_IC,delta);
      p.Add(op,RT_U0,p.Address(other),addr);
      p.Run();
      Check(!p.code[o].local_reg && bool(p.code[k].local_reg)==fits,
            "both swap operands cover the full access width");
    }
  for (const auto op:{IC_EQU_EQU,IC_NOT_EQU})
    for (bool reverse:{false,true}) {
      CProbe p;
      auto &slot=p.Member(p.i64,-16);
      auto &keep=p.Member(p.i64,-8);
      auto s=p.Access(slot),k=p.Access(keep);
      auto addr=p.Address(slot),value=p.Add(IC_IMM_I64,RT_I64);
      p.Add(op,RT_I64,reverse?value:addr,reverse?addr:value);
      p.Run();
      Check(!p.code[s].local_reg && p.code[k].local_reg,
            "address comparison leaves only the compared local in memory");
    }
}

void FrameIndexProbe()
{
  enum Kind { Array,Field,Word,FirstArg,LastArg,Misaligned,PastArgs,ShortSlot };
  enum Use { Index,TooMany,WrongAxis,Escape,NoLoad,WrongOffset };
  for (auto kind:{Array,Field,Word,FirstArg,LastArg,Misaligned,PastArgs,ShortSlot})
    for (auto use:{Index,TooMany,WrongAxis,Escape,NoLoad,WrongOffset}) {
      CProbe p;
      CHashClass types[]{p.u8,p.ptr};
      CArrayDim dim{nullptr,use==TooMany?9:8,1},other=dim;
      const int displacement=kind==Field?8:0;
      p.aggregate.size=16;
      const int offsets[]{-24,-24,-24,16,24,17,32,16};
      auto &slot=p.Member(kind==Array?types[0]:kind==Field?p.aggregate:p.i64,offsets[kind]);
      if (kind==ShortSlot)
        slot.size=4;
      CMemberLst field{};
      if (kind==Array) {
        slot.dim.next=&dim;
        slot.dim.total_cnt=slot.size=8;
      } else {
        field.dim.next=&dim;
        field.member_class=types;
        field.offset=displacement;
        field.size=8;
        slot.member_class->member_lst_and_root=&field;
      }
      auto &index=p.Member(p.i64,-32),&keep=p.Member(p.i64,-40);
      auto k=p.Access(keep);
      auto s=kind>=Word?p.Access(slot):NO_IC;
      auto base=p.Address(slot);
      if (displacement || use==WrongOffset)
        base=p.Add(IC_ADD_CONST,RT_I64,base,NO_IC,displacement+(use==WrongOffset));
      auto cast=p.Add(IC_HOLYC_TYPECAST,RT_I64,base);
      p.code[cast].dim=use==WrongAxis?&other:&dim;
      p.code[cast].cls=types+1;
      auto i=p.Access(index);
      auto addr=p.Add(IC_ADD,RT_I64,cast,i);
      if (use!=NoLoad) {
        auto load=p.Add(IC_DEREF,RT_U8,addr);
        p.code[load].cls=types;
      }
      if (use==Escape)
        p.Add(IC_HOLYC_TYPECAST,RT_I64,addr);
      p.Run();
      const bool valid=use==Index && kind<=LastArg;
      Check(bool(p.code[i].local_reg)==valid && bool(p.code[k].local_reg)==valid,
            "the index must refer to the declared array at its original offset");
      Check(!p.Promoted(slot) && (s==NO_IC || !p.code[s].local_reg),
            "indexed writes and direct reads use the same memory");
    }
}

void VarArgProbe()
{
  enum Use { Count,Forward,Index,Fixed,Escape,BadOffset,BadDim,Static,Duplicate,NoCount,
             CountDim,CountTotal,VectorDim };
  for (unsigned fixed:{0U,1U,2U})
    for (auto use:{Count,Forward,Index,Fixed,Escape,BadOffset,BadDim,Static,Duplicate,NoCount,
                   CountDim,CountTotal,VectorDim}) {
      CProbe p;
      p.fun.arg_cnt=fixed;
      p.fun.cls.flags=FF_DOT_DOT_DOT;
      for (unsigned n=0;n<fixed;n++)
        p.Access(p.Member(p.i64,16+8*n));
      CHashClass types[]{p.i64,p.ptr};
      CArrayDim dim{nullptr,use==BadDim?126:127,1};
      auto &argc=p.Member(types[0],16+8*fixed);
      auto &argv=p.Member(types[0],24+8*fixed+(use==BadOffset));
      argc.flags=use==NoCount?0:MLF_DOT_DOT_DOT;
      argv.flags=MLF_DOT_DOT_DOT;
      if (use==Static)
        argv.flags|=MLF_STATIC;
      // PrsDotDotDot starts with two zeroed MemberLstNew records.
      argc.dim={nullptr,use==CountDim,use==CountTotal};
      argv.dim={&dim,use==VectorDim,127};
      if (use==Duplicate) {
        auto &other=p.Member(types[0],argc.offset);
        other.flags=MLF_DOT_DOT_DOT;
        other.dim={};
      }
      auto &keep=p.Member(p.i64,-8);
      auto k=p.Access(keep),c=p.Access(argc);
      if (use==Forward) {
        auto push=p.Add(IC_PUSH,RT_I64,p.Address(argv));
        p.code[push].runtime=false;
        p.Add(IC_CALL,RT_U0,push,1);
      } else if (use==Index || use==Escape) {
        auto cast=p.Add(IC_HOLYC_TYPECAST,RT_I64,p.Address(argv));
        p.code[cast].dim=&dim;
        p.code[cast].cls=types+1;
        auto addr=p.Add(IC_ADD,RT_I64,cast,c);
        auto load=p.Add(IC_DEREF,RT_I64,addr);
        p.code[load].cls=types;
        if (use==Escape)
          p.Add(IC_HOLYC_TYPECAST,RT_I64,addr);
      } else if (use==Fixed) {
        auto a=p.Add(IC_ADD_CONST,RT_I64,p.Address(argv),NO_IC,16);
        auto load=p.Add(IC_DEREF,RT_I64,a);
        p.code[load].cls=types;
      }
      p.Run();
      const bool valid=use<=Fixed;
      Check(p.plan.count==(valid?fixed+2:0) && !p.Promoted(argv),
            "argv stays in the caller's frame");
      Check(bool(p.code[c].local_reg)==valid && bool(p.code[k].local_reg)==valid,
            "only a well-formed variadic frame can use register locals");
    }
}

void FrameAliasProbe()
{
  for (int offset:{-8,16})
    for (bool take_address:{false,true}) {
      CProbe p;
      CHashClass u64=p.i64;
      u64.raw_type=RT_U64;
      auto &word=p.Member(p.i64,offset),&keep=p.Member(p.i64,-16);
      auto w=p.Access(word),u=p.Access(word,&u64),f=p.Access(word,&p.f64);
      auto ptr=p.Access(word,&p.ptr),k=p.Access(keep);
      if (take_address) {
        auto push=p.Add(IC_PUSH,RT_I64,p.Address(word));
        p.code[push].runtime=false;
        p.Add(IC_CALL,RT_U0,push,1);
      }
      auto after=p.Access(word);
      p.Run();
      Check(p.Promoted(word)!=take_address && p.code[k].local_reg,
            "taking a word address leaves the unrelated local in a register");
      for (auto i:{w,u,f,ptr,after})
        Check(p.code[i].local_reg==(take_address?0:word.reg),
              "every full-width view uses the same storage");
      Check(p.code[f].type==RT_F64 && p.code[u].type==RT_U64 &&
            p.code[ptr].cls==&p.ptr,"the expression keeps its own type");
    }
  for (auto op:{IC_ASSIGN,IC_MOD_U64,IC_STRLEN})
    for (int offset:{-8,16}) {
      CProbe p;
      auto &slot=p.Member(p.i64,offset),&other=p.Member(p.ptr,-16);
      auto s=p.Access(slot),o=p.Access(other),a=p.Address(slot);
      if (op==IC_ASSIGN) {
        auto assign=p.Add(op,RT_I64,o,a);
        p.code[assign].cls=&p.ptr;
      } else if (op==IC_MOD_U64)
        p.Add(op,RT_U64,a,p.Add(IC_IMM_I64,RT_I64,NO_IC,NO_IC,10));
      else
        p.Add(op,RT_I64,a);
      auto after=p.Access(slot);
      p.Run();
      Check(!p.code[s].local_reg && !p.code[after].local_reg && p.code[o].local_reg,
            "a local pointer, ModU64 or StrLen keeps the addressed slot in memory");
    }
  for (auto op:{IC_ASSIGN,IC_MOD_U64,IC_STRLEN}) {
    CProbe p;
    auto &slot=p.Member(p.i64,-16),&other=p.Member(p.i64,-8);
    auto o=p.Access(other),a=p.Address(slot);
    if (op==IC_ASSIGN) {
      auto assign=p.Add(op,RT_I64,o,a);
      p.code[assign].cls=&p.i64;
    } else if (op==IC_MOD_U64)
      p.Add(op,RT_U64,o,a);
    else
      p.Add(op,RT_I64,p.Add(IC_ADD_CONST,RT_I64,a,NO_IC,8));
    p.Run();
    Check(!p.plan.count,"untyped addresses and the divisor still expose the frame");
  }
}

void FrameViewProbe()
{
  for (int offset:{-8,16}) {
    CProbe p;
    CHashClass words=p.ptr;
    auto &ptr=p.Member(p.ptr,offset);
    auto d=p.Access(ptr),w=p.Access(ptr,&words);
    p.Add(IC__PP,RT_I64,w,NO_IC,2);
    auto after=p.Access(ptr);
    p.Run();
    Check(p.Promoted(ptr) && p.code[d].local_reg==ptr.reg &&
          p.code[w].local_reg==ptr.reg && p.code[after].local_reg==ptr.reg,
          "pointer views share the same register before and after an update");
    Check(p.code[w].cls==&words && p.code[after].cls==&p.ptr,
          "each pointer access keeps its own element type");
  }
  for (const auto op:{IC_BT,IC_BTS,IC_BTR,IC_BTC,IC_LBTS,IC_LBTR,IC_LBTC}) {
    CProbe p;
    auto &mask=p.Member(p.i64,-8);
    auto &bit=p.Member(p.i64,16);
    auto m=p.Access(mask),b=p.Access(bit);
    p.Add(op,RT_U8,p.Address(mask),b);
    auto after=p.Access(mask);
    p.Run();
    Check(!p.Promoted(mask) && !p.code[m].local_reg && !p.code[after].local_reg,
          "bit instructions read and write the stack copy of the mask");
    Check(p.plan.count==1 && p.Promoted(bit) && p.code[b].local_reg==bit.reg,
          "the bit index stays eligible for a register");
  }
  for (bool narrow:{false,true}) {
    CProbe p;
    auto &base=p.Member(narrow?p.u8:p.i64,-16);
    auto &other=p.Member(p.i64,-8);
    auto addr=p.Address(base);
    if (!narrow)
      addr=p.Add(IC_ADD_CONST,RT_I64,addr,NO_IC,1);
    auto bit=p.Add(IC_IMM_I64,RT_I64,NO_IC,NO_IC,7);
    p.Add(IC_BTC,RT_U8,addr,bit);
    p.Access(other);
    p.Run();
    Check(!p.plan.count,"a bit base must provide a complete aligned slot");
  }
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
    Check(bool(p.code[o].local_reg)==!escape,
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
    Check(!p.code[direct].local_reg &&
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
    auto &fp=p.Member(p.f64,-24);
    auto t=p.Access(target),n=p.Access(narrow),f=p.Access(fp);
    p.Run();
    Check(p.plan.count==2 && p.Promoted(target) && p.code[t].local_reg &&
          p.Promoted(narrow) && p.code[n].local_reg,
          "word and narrow integers can share register allocation");
    Check(!p.Promoted(fp) && !p.code[f].local_reg,
          "ordinary floating slots stay in memory");
    const auto &word=p.plan.regs[0].m==&target?p.plan.regs[0]:p.plan.regs[1];
    const auto &small=p.plan.regs[0].m==&narrow?p.plan.regs[0]:p.plan.regs[1];
    Check(word.offset==-8 && small.offset==-9,"register locals keep their original offsets");
  }
  for (bool narrow:{false,true}) {
    CProbe p;
    auto &target=p.Member(p.i64,-8,REG_ALLOC);
    auto &other=p.Member(p.i64,-16,REG_NONE);
    auto t=p.Access(target);
    auto view=p.Access(other,narrow?&p.u8:&p.f64);
    p.Run();
    Check(!p.code[view].local_reg && p.code[t].local_reg,
          "a byte or F64 view of a noreg local leaves unrelated locals eligible");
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

void SubSwitchProbe()
{
  for (int8_t reg:{REG_UNDEF,REG_ALLOC,int8_t(15)}) {
    CProbe p;
    auto &m=p.Member(p.i64,-8,reg);
    auto before=p.Access(m);
    auto outer=p.Add(IC_LABEL,RT_U0);
    p.code[outer].next=p.Add(IC_SUB_ENTRY,RT_U0);
    auto inner=p.Add(IC_LABEL,RT_U0);
    p.code[inner].next=p.Add(IC_SUB_ENTRY,RT_U0);
    auto body=p.Access(m);
    p.Add(IC_RET,RT_U0);
    p.Add(IC_SUB_CALL,RT_U0,NO_IC,inner);
    p.Add(IC_RET,RT_U0);
    auto call=p.Add(IC_SUB_CALL,RT_U0,NO_IC,outer);
    auto after=p.Access(m);
    p.Run();
    Check(p.plan.count==1 && p.Promoted(m) &&
          (reg!=15 || m.reg==reg),"nested switch groups share a register plan");
    Check(p.code[before].local_reg==m.reg && p.code[body].local_reg==m.reg &&
          p.code[after].local_reg==m.reg,"local stays live across group calls");
    p.code[call].right=before;
    p.Run();
    Check(!p.plan.count && !p.code[body].local_reg,
          "a non-label call target cancels promotion");
  }
}

void ControlProbe()
{
  for (auto op:{IC_GET_RFLAGS,IC_CARRY,IC_SET_RFLAGS}) {
    CProbe p;
    auto &named=p.Member(p.i64,-8,13);
    auto &local=p.Member(p.i64,-16,REG_ALLOC);
    auto before=p.Access(named);
    auto flags=p.Access(local);
    if (op==IC_SET_RFLAGS)
      p.Add(op,RT_U0,flags);
    else
      p.Add(IC_ASSIGN,RT_I64,flags,p.Add(op,RT_I64));
    auto after=p.Access(named);
    p.Run();
    Check(p.Promoted(named) && p.code[before].local_reg==13 &&
          p.code[after].local_reg==13,"flag intrinsics preserve named registers");
    Check(p.Promoted(local) && p.code[flags].local_reg==local.reg,
          "flag intrinsics preserve automatic registers");
  }
  for (auto op:{IC_CALL_TRY,IC_CATCH_ENTRY,IC_SUB_CALL,
               IC_SUB_ENTRY,IC_RET,IC_GET_LABEL,IC_SET_RBP,IC_SET_RSP,IC_POP}) {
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

void AssemblyFrameProbe()
{
  CProbe p;
  p.fun.cls.size=-256;
  for (unsigned width:{1,2,4,8}) {
    for (unsigned op:{0x89,0x8B}) {
      for (int disp:{-257,-256,-129,-128,-8,-7,-4,-2,-1,0,8,15,16,24,25,28,30,31,32,
                    INT32_MIN,INT32_MAX}) {
        const bool local=disp>=-256 && disp<=-int(width);
        const bool arg=disp>=16 && disp<=32-int(width);
        const bool small=disp>=-128 && disp<=127;
        uint8_t ins[7];
        size_t n=0;
        if (width==2 || width==8)
          ins[n++]=width==2?0x66:0x48;
        ins[n++]=op-(width==1);
        const size_t modrm=n++;
        for (unsigned i=0;i<(small?1U:4U);i++)
          ins[n++]=uint32_t(disp)>>(8*i);
        for (unsigned reg=0;reg<8;reg++) {
          ins[modrm]=(small?0x45:0x85)|(reg<<3);
          Check(OptAsmRegSafe(ins,n,&p.fun)==((local || arg) && (width==1 || reg<4)),
                "only scratch MOV operands inside the fixed frame");
          Check(!OptAsmRegSafe(ins,n-1,&p.fun) && !OptAsmRegSafe(ins,n),
                "frame MOV needs the entire displacement and a function");
        }
      }
    }
  }
  constexpr uint8_t moves[]{0x48,0x8B,0x55,16,0x48,0x89,0x55,0xF8,0x90,0x49,0x89,0xC1};
  Check(OptAsmRegSafe(moves,9,&p.fun) && !OptAsmRegSafe(moves,sizeof(moves),&p.fun),
        "frame loads and stores do not hide a write to R9");

  for (unsigned reg=0;reg<8;reg++) {
    for (unsigned rm=0;rm<8;rm++) {
      const auto modrm=uint8_t(0xC0|(reg<<3)|rm);
      uint8_t extend[]{0x48,0x0F,0xB6,modrm};
      Check(OptAsmRegSafe(extend,4)==(reg<4 && rm<4) &&
            OptAsmRegSafe(extend+1,3)==(reg<4),"MOVZX rejects SPL through DIL");
      extend[2]=0xBF;
      Check(OptAsmRegSafe(extend+1,3)==(reg<4 && rm<4),
            "MOVSX must read a scratch word");
      uint8_t add[]{0x66,0x13,modrm};
      Check(OptAsmRegSafe(add,3)==(reg<4 && rm<4),"ADC needs two scratch words");
      uint8_t unary[]{0x48,0xFF,modrm};
      Check(OptAsmRegSafe(unary,3)==(reg<2 && rm<4),
            "INC and DEC exclude indirect calls, jumps and pushes");
      unary[1]=0xF7;
      Check(OptAsmRegSafe(unary,3)==(reg>=2 && rm<4),
            "negation, products and division take a single operand");
    }
  }
  for (int disp:{-9,-8,-4,-2,-1,0,8,15,16,24,25,28,30,31,32}) {
    const auto d=uint8_t(disp);
    auto fits=[&](int width) {
      return disp<=-width || (disp>=16 && disp+width<=32);
    };
    uint8_t narrow[]{0x48,0x0F,0xB7,0x55,d};
    Check(OptAsmRegSafe(narrow,5,&p.fun)==fits(2),"MOVZX checks the source width");
    uint8_t sign[]{0x48,0x63,0x4D,d};
    Check(OptAsmRegSafe(sign,4,&p.fun)==fits(4),"MOVSXD reads four bytes");
    uint8_t store[]{0x48,0xC7,0x45,d,0x49,0x89,0xC1,0xCC,0x49,0x89,0xC1};
    for (size_t n=1;n<=sizeof(store);n++)
      Check(OptAsmRegSafe(store,n,&p.fun)==(n==8 && fits(8)),
            "MOV consumes imm32 and writes a complete qword");
    uint8_t rotate[]{0x66,0xC1,0x4D,d,3};
    Check(!OptAsmRegSafe(rotate,4,&p.fun) &&
          OptAsmRegSafe(rotate,5,&p.fun)==fits(2),"ROR requires an entire count");
    uint8_t inc[]{0xFE,0x45,d};
    Check(OptAsmRegSafe(inc,3,&p.fun)==fits(1),"INC fits the final byte");
    for (unsigned cond=0;cond<16;cond++) {
      uint8_t set[]{0x0F,uint8_t(0x90+cond),0x45,d};
      uint8_t move[]{0x48,0x0F,uint8_t(0x40+cond),0x55,d};
      Check(OptAsmRegSafe(set,4,&p.fun)==fits(1) && !OptAsmRegSafe(set,3,&p.fun),
            "SETcc writes one byte");
      Check(OptAsmRegSafe(move,5,&p.fun)==fits(8),"CMOVcc checks its source");
    }
    for (unsigned reg=0;reg<8;reg++) {
      const auto rm=uint8_t(0x45+(reg<<3));
      uint8_t bit[]{0xF0,0x48,0x0F,0xBA,rm,d,0xFF};
      Check(OptAsmRegSafe(bit,7,&p.fun)==(reg>=5 && fits(8)) &&
                OptAsmRegSafe(bit+1,6,&p.fun)==(reg>=4 && fits(8)),
            "only modifying bit operations can use LOCK");
      for (size_t n=1;n<sizeof(bit);n++)
        Check(!OptAsmRegSafe(bit,n,&p.fun),"incomplete locked bit index");
      for (unsigned op:{0xA3,0xAB,0xB3,0xBB}) {
        uint8_t indexed[]{0x0F,uint8_t(op),rm,d};
        Check(!OptAsmRegSafe(indexed,4,&p.fun),"variable bit offset can escape the frame");
      }
      for (unsigned op:{0xB0,0xB1,0xC0,0xC1}) {
        uint8_t exchange[]{0xF0,0x0F,uint8_t(op),rm,d};
        const bool valid=(op&1)?reg<4 && fits(4):fits(1);
        Check(OptAsmRegSafe(exchange,5,&p.fun)==valid &&
                  OptAsmRegSafe(exchange+1,4,&p.fun)==valid,"exchange operand widths");
      }
    }
  }
}

void AssemblyLocalsProbe()
{
  constexpr uint8_t block[]{0x9C,0xFA,0xF3,0x90,0xFB,0x9D,0x90};
  Check(OptAsmRegSafe(block,sizeof(block)),"flag save, wait and restore");
  Check(!OptAsmRegSafe(block,3),"reject a truncated PAUSE");
  constexpr uint8_t clock[]{0x0F,0x31,0x48,0xC1,0xE2,32,0x48,0x03,0xC2};
  Check(OptAsmRegSafe(clock,sizeof(clock)),"RDTSC, SHL RDX,32 and ADD RAX,RDX");
  for (size_t n=1;n<sizeof(clock);n++)
    Check(OptAsmRegSafe(clock,n)==(n==2 || n==6),"clock instruction boundaries");
  constexpr uint8_t leaf[]{0x33,0xC0,0x48,0x0F,0xA2};
  Check(OptAsmRegSafe(leaf,sizeof(leaf)),"CPUID uses only scratch registers");
  constexpr uint8_t imm[]{0x48,0xBB,0x49,0x89,0xC1,0xE8,0xCC,0x0F,0x05,0xF3,0x90};
  Check(OptAsmRegSafe(imm,sizeof(imm)),"skip the entire MOV RBX immediate");
  for (size_t n=1;n<10;n++)
    Check(!OptAsmRegSafe(imm,n),"reject incomplete MOV RBX immediates");
  constexpr uint8_t extended[]{0x49,0x89,0xC1};
  Check(!OptAsmRegSafe(extended,sizeof(extended)),"R9 is a live temporary");
  constexpr uint8_t test[]{0xA8,1,0x66,0xA9,0x48,0x89,0xA9,0x49,0x89,0xC1,0xCC};
  for (size_t n=1;n<=sizeof(test);n++)
    Check(OptAsmRegSafe(test,n)==(n==2 || n==6 || n==11),
          "accumulator TEST consumes the full immediate");
  constexpr uint8_t high[]{0x48,0x0F,0xC0,0xE4};
  Check(!OptAsmRegSafe(high,4) && OptAsmRegSafe(high+1,3),"XADD AH cannot use REX");
  constexpr uint8_t bad_tail[]{0x0F,0x31,0x48,0x8B,0x34,0x24};
  Check(!OptAsmRegSafe(bad_tail,sizeof(bad_tail)),"stack load after RDTSC");
  constexpr uint8_t carry[]{0xF9,0x0F,0x92,0xC4,0xF5,0xF8};
  Check(OptAsmRegSafe(carry,sizeof(carry)) && !OptAsmRegSafe(carry,3),
        "SETC AH requires a complete register operand");
  for (unsigned i=0;i<256;i++) {
    for (unsigned cond=0x90;cond<0xA0;cond++) {
      uint8_t set[]{0x48,0x0F,uint8_t(cond),uint8_t(i)};
      Check(OptAsmRegSafe(set+1,3)==((i&0xF8)==0xC0) && !OptAsmRegSafe(set,4),
            "SETcc only accepts byte registers without REX");
    }
    const bool direct=i>=0xC0 && (i&7)<4;
    for (unsigned op:{0x40,0x4F,0xA3,0xAB,0xB3,0xBB,0xBC,0xBD,0xA5,0xAD,0xB1,0xC1}) {
      uint8_t pair[]{0xF0,0x48,0x0F,uint8_t(op),uint8_t(i)};
      Check(OptAsmRegSafe(pair+1,4)==(direct && !(i&0x20)) &&
                !OptAsmRegSafe(pair,5),"scratch register pair without LOCK");
    }
    uint8_t move[]{0x48,0x8B,uint8_t(i)};
    Check(OptAsmRegSafe(move,sizeof(move))==(direct && ((i>>3)&7)<4),
          "MOV requires two scratch registers");
    uint8_t shift[]{0x48,0xC1,uint8_t(i),8};
    Check(OptAsmRegSafe(shift,sizeof(shift))==direct,"shift destination register");
    uint8_t literal[]{0x48,0xC7,uint8_t(i),0,0,0,0};
    Check(OptAsmRegSafe(literal,sizeof(literal))==(direct && !(i&0x38)),
          "MOV r64,imm32 requires group zero");
    uint8_t bytes[]{0x90,uint8_t(i),0x9D};
    Check(OptAsmRegSafe(bytes,sizeof(bytes))==
          ((i>=0x90 && i<=0x93) || i==0x98 || i==0x99 ||
           (0x9C<=i && i<=0x9F) || i==0xA8 || i==0xF5 || (0xF8<=i && i<=0xFB) ||
           (i>=0xB0 && i<=0xB7) || (i<0x40 && (i&7)==4)),
          "unknown instructions keep the frame");
    bytes[0]=0xF3;
    Check(OptAsmRegSafe(bytes,sizeof(bytes))==(i==0x90),
          "only accept the complete PAUSE encoding");
  }
  for (unsigned mode=0;mode<4;mode++) {
    CProbe p;
    auto &a=p.Member(p.i64,-8);
    auto before=p.Access(a);
    auto first=p.Add(IC_ASM,RT_U0);
    auto after=p.Access(a);
    auto last=p.Add(IC_ASM,RT_U0);
    p.code[first].asm_reg_safe=mode!=1;
    p.code[last].asm_reg_safe=mode!=2;
    p.Run(mode==3);
    Check(p.Promoted(a)==(mode==0) && p.code[before].local_reg==(mode?0:6) &&
          p.code[after].local_reg==p.code[before].local_reg,
          "all assembly blocks must preserve register locals");
  }
}

void LabelUseProbe()
{
  CProbe p;
  auto label=[&](unsigned uses=0) {return p.Add(IC_LABEL,RT_U0,NO_IC,NO_IC,uses);};
  auto final=label(),branch=label(),unused=label(),sub=label(),handler=label(),dft=label(1);
  auto edge=[&](CICode op,uint32_t target) {return p.Add(op,RT_U0,NO_IC,target);};
  auto start=edge(IC_BR_ZERO,branch);
  auto jump=edge(IC_JMP,final);
  auto dead_call=edge(IC_SUB_CALL,sub);
  auto dead_jump=edge(IC_JMP,unused);
  auto skipped=p.Add(IC_END_EXP,RT_U0);
  auto live=p.Add(IC_END_EXP,RT_U0);
  auto ret=edge(IC_RETURN_VAL,final);
  auto resume=p.Add(IC_END_EXP,RT_U0);
  auto last=p.Add(IC_END_EXP,RT_U0);
  p.Add(IC_GET_LABEL,RT_I64,NO_IC,handler);
  CSwitchTable table{0,0,dft,branch};
  p.Add(IC_SWITCH,RT_U0,NO_IC,NO_IC,reinterpret_cast<uintptr_t>(&table));
  auto prev=start;
  for (auto i:{jump,dead_call,dead_jump,unused,skipped,sub,branch,live,ret,handler,
               resume,dft,final,last}) {
    p.code[prev].next=i;
    prev=i;
  }
  auto *code=p.code.data();
  OptLabelUses(code,p.code.size());
  Check(code[final].data==2 && code[branch].data==1,"return and branch references");
  Check(code[unused].data==1 && code[sub].data==1,"dead targets still counted in pass 3");
  Check(code[dft].data==2 && code[handler].data==1,"default and handler references");
  OptDeadCode(code,start,last);
  Check(!code[unused].data && !code[sub].data,"discarded jump and call release their labels");
  Check(code[jump].next==unused && code[unused].next==sub && code[sub].next==branch,
        "unused labels keep their address without reviving statements");
  Check(code[branch].next==live && code[live].next==ret && code[ret].next==handler &&
        code[handler].next==resume && code[resume].next==dft && code[dft].next==final,
        "referenced entries resume execution");

  CProbe q;
  auto stop=q.Add(IC_RET,RT_U0);
  prev=stop;
  for (unsigned i=0;i<4096;i++) {
    auto next=q.Add(i&1?IC_END_EXP:IC_LABEL,RT_U0);
    q.code[prev].next=next;
    prev=next;
  }
  last=prev;
  OptDeadCode(q.code.data(),stop,last);
  Check(last==prev-1 && q.code[last].next==NO_IC,"drop dead tail after many labels");
  unsigned labels=0;
  for (auto i=q.code[stop].next;i!=NO_IC;i=q.code[i].next)
    labels+=q.code[i].code==IC_LABEL;
  Check(labels==2048,"all unreferenced label addresses survive");
}

}

int main()
{
  try {
    Check(CmpFillTables(nullptr),"Compiler register tables");
    IntermediateTableProbe();
    RegisterTableProbe();
    AllocationProbe();
    PressureProbe();
    RankProbe();
    AliasProbe();
    FloatRegisterProbe();
    NarrowArgumentProbe();
    CallArgumentProbe();
    FrameFieldProbe();
    FrameIndexProbe();
    VarArgProbe();
    FrameAliasProbe();
    FrameViewProbe();
    FrameExposureProbe();
    ContextProbe();
    SubSwitchProbe();
    ControlProbe();
    NamedAssemblyProbe();
    AssemblyFrameProbe();
    AssemblyLocalsProbe();
    LabelUseProbe();
    std::free(cmp.to_reg_vars_map);
    std::free(cmp.non_ptr_vars_map);
    std::free(cmp.dual_U16_tokens1);
    std::free(cmp.dual_U16_tokens2);
    std::free(cmp.dual_U16_tokens3);
    std::free(cmp.binary_ops);
    std::cout<<"OptPass3: "<<checks<<" checks passed\n";
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
