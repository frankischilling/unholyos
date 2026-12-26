#include "../../Compiler/CompilerA.UHPP"

#include <bit>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
unsigned checks;

void Check(bool result,const char *name)
{
  if (!result)
    throw std::runtime_error(name);
  checks++;
}

struct CProbe
{
  std::vector<CIntermediateCode> code;

  uint32_t Add(CICode op,CRawType type,uint32_t left=NO_IC,
               uint32_t right=NO_IC,uint64_t bits=0,bool runtime=false,
               bool chain=false)
  {
    code.push_back({bits,left,right,op,type,chain,false,runtime});
    return code.size()-1;
  }

  uint32_t Int(uint64_t bits,CRawType type=RT_I64)
  {
    return Add(IC_IMM_I64,type,NO_IC,NO_IC,bits);
  }

  uint32_t Float(double value)
  {
    return Add(IC_IMM_F64,RT_F64,NO_IC,NO_IC,std::bit_cast<uint64_t>(value));
  }

  void Run()
  {
    OptPass012(code.data(),code.size());
  }

  void Value(uint32_t i,uint64_t value,const char *name)
  {
    Check(code[i].data==value && code[i].left==NO_IC && code[i].right==NO_IC &&
          code[i].code==(code[i].type==RT_F64?IC_IMM_F64:IC_IMM_I64),name);
  }

  void FloatValue(uint32_t i,double value,const char *name)
  {
    Value(i,std::bit_cast<uint64_t>(value),name);
  }
};

void IntegerProbe()
{
  CProbe p;
  auto one=p.Int(1),two=p.Int(2),three=p.Int(3),four=p.Int(4),
       neg=p.Int(-17),wide=p.Int(UINT64_MAX,RT_U64),zero=p.Int(0),
       min=p.Int(INT64_MIN),minus_one=p.Int(-1),
       narrow=p.Int(127,RT_I8),byte=p.Int(2,RT_U8);
  auto mul=p.Add(IC_MUL,RT_I64,two,three);
  auto sum=p.Add(IC_ADD,RT_I64,one,mul);
  auto div=p.Add(IC_DIV,RT_I64,neg,four);
  auto rem=p.Add(IC_MOD,RT_I64,neg,four);
  auto udiv=p.Add(IC_DIV,RT_U64,wide,two);
  auto shift=p.Add(IC_SHL,RT_I64,one,p.Int(70));
  auto sright=p.Add(IC_SHR,RT_I64,neg,two);
  auto uright=p.Add(IC_SHR,RT_U64,wide,two);
  auto add_wrap=p.Add(IC_ADD,RT_U64,wide,one);
  auto neg_wrap=p.Add(IC_UNARY_MINUS,RT_I64,min);
  auto narrow_add=p.Add(IC_ADD,RT_U8,narrow,byte);
  auto mixed_cmp=p.Add(IC_LESS,RT_I64,neg,byte);
  auto scmp=p.Add(IC_LESS,RT_I64,neg,two);
  auto bnot=p.Add(IC_NOT,RT_I64,zero);
  auto bxor=p.Add(IC_XOR_XOR,RT_I64,one,three);
  auto inv=p.Add(IC_COM,RT_I64,four);
  auto bits=p.Add(IC_OR,RT_I64,two,four);
  auto cast=p.Add(IC_HOLYC_TYPECAST,RT_U8,p.Int(0x1234));
  CHashClass cls{};
  p.code[cast].cls=&cls;
  p.code[cast].grouped=true;
  auto minv=p.Add(IC_MIN_I64,RT_I64,two,neg);
  auto maxv=p.Add(IC_MAX_I64,RT_I64,two,neg);
  auto sqr=p.Add(IC_SQR_I64,RT_I64,neg);
  auto usqr=p.Add(IC_SQR_U64,RT_U64,wide);
  auto umin=p.Add(IC_MIN_U64,RT_U64,two,wide);
  auto umax=p.Add(IC_MAX_U64,RT_U64,two,wide);
  auto abs=p.Add(IC_ABS_I64,RT_I64,neg);
  auto absmin=p.Add(IC_ABS_I64,RT_I64,min);
  auto sign=p.Add(IC_SIGN_I64,RT_I64,neg);
  auto signzero=p.Add(IC_SIGN_I64,RT_I64,zero);
  auto signpos=p.Add(IC_SIGN_I64,RT_I64,three);
  auto boolean=p.Add(IC_TO_BOOL,RT_I8,wide);
  auto upper=p.Add(IC_TOUPPER,RT_I64,p.Int('z'));
  auto unchanged=p.Add(IC_TOUPPER,RT_I64,p.Int(0x10061));
  auto lowbit=p.Add(IC_BSF,RT_I64,p.Int(0x8000000000000010ULL));
  auto highbit=p.Add(IC_BSR,RT_I64,p.Int(0x8000000000000010ULL));
  auto scan_zero=p.Add(IC_BSF,RT_I64,zero);
  auto fault=p.Add(IC_DIV,RT_I64,one,zero);
  auto overflow=p.Add(IC_DIV,RT_I64,min,minus_one);
  auto rem_fault=p.Add(IC_MOD,RT_I64,min,minus_one);
  p.Run();
  p.Value(sum,7,"nested arithmetic");
  p.Value(div,-4,"signed division");
  p.Value(rem,-1,"signed remainder");
  p.Value(udiv,UINT64_MAX/2,"unsigned division");
  p.Value(shift,64,"masked shift count");
  p.Value(sright,-5,"arithmetic shift");
  p.Value(uright,UINT64_MAX/4,"logical shift");
  p.Value(add_wrap,0,"integer wrap");
  p.Value(neg_wrap,INT64_MIN,"signed negation wrap");
  p.Value(narrow_add,129,"narrow arithmetic result is not a load");
  p.Value(mixed_cmp,0,"mixed comparison uses unsigned interpretation");
  p.Value(scmp,1,"signed comparison");
  p.Value(bnot,1,"logical not");
  p.Value(bxor,0,"logical xor");
  p.Value(inv,~uint64_t{4},"complement");
  p.Value(bits,6,"bitwise operation");
  p.Value(cast,0x1234,"literal bit cast");
  Check(p.code[cast].type==RT_U8 && p.code[cast].cls==&cls &&
        p.code[cast].grouped,"cast metadata");
  Check(p.code[minv].code==IC_MIN_I64 && p.code[maxv].code==IC_MAX_I64 &&
        p.code[umin].code==IC_MIN_U64 && p.code[umax].code==IC_MAX_U64 &&
        p.code[minv].left==two && p.code[minv].right==neg,
        "literal min/max keep both comparison operands");
  Check(p.code[sqr].code==IC_SQR_I64 && p.code[usqr].code==IC_SQR_U64,
        "literal squares retain the high half in RDX");
  Check(p.code[abs].code==IC_ABS_I64 && p.code[absmin].code==IC_ABS_I64 &&
        p.code[sign].code==IC_SIGN_I64 && p.code[signzero].code==IC_SIGN_I64 &&
        p.code[signpos].code==IC_SIGN_I64,"absolute value and sign retain flags");
  p.Value(boolean,1,"integer Boolean conversion");
  Check(p.code[upper].code==IC_TOUPPER && p.code[unchanged].code==IC_TOUPPER &&
        p.code[p.code[unchanged].left].data==0x10061,"uppercase keeps full operand");
  p.Value(lowbit,4,"low bit scan");
  p.Value(highbit,63,"high bit scan");
  p.Value(scan_zero,UINT64_MAX,"zero bit scan");
  Check(p.code[fault].code==IC_DIV && p.code[overflow].code==IC_DIV &&
        p.code[rem_fault].code==IC_MOD,"division faults stay executable");
}

void FloatProbe()
{
  CProbe p;
  auto one=p.Float(1.0),three=p.Float(3.0),two=p.Float(2.0),
       x=p.Float(2.5),y=p.Float(1.5),zero=p.Float(0.0),negzero=p.Float(-0.0);
  auto add=p.Add(IC_ADD,RT_F64,x,p.Int(6));
  auto sub=p.Add(IC_SUB,RT_F64,x,y);
  auto mul=p.Add(IC_MUL,RT_F64,x,two);
  auto div=p.Add(IC_DIV,RT_F64,three,two);
  auto mod=p.Add(IC_MOD,RT_F64,x,y);
  auto eq=p.Add(IC_EQU_EQU,RT_I64,zero,negzero);
  auto req=p.Add(IC_EQU_EQU,RT_I64,zero,negzero,0,true);
  auto rne=p.Add(IC_NOT_EQU,RT_I64,zero,negzero,0,true);
  auto qnan=p.Float(std::bit_cast<double>(0x7FF8000000000023ULL));
  auto qnan2=p.Float(std::bit_cast<double>(0x7FF8000000000024ULL));
  auto nan_eq=p.Add(IC_EQU_EQU,RT_I64,qnan,qnan,0,true);
  auto nan_ne=p.Add(IC_NOT_EQU,RT_I64,qnan,qnan2,0,true);
  auto cmp=p.Add(IC_LESS,RT_I64,x,three);
  auto neg=p.Add(IC_UNARY_MINUS,RT_F64,zero);
  auto not_zero=p.Add(IC_NOT,RT_F64,negzero);
  auto to_int=p.Add(IC_TO_I64,RT_I64,three);
  auto to_float=p.Add(IC_TO_F64,RT_F64,p.Int(-17));
  auto inexact=p.Add(IC_DIV,RT_F64,one,three);
  auto divzero=p.Add(IC_DIV,RT_F64,one,zero);
  auto rounded=p.Add(IC_ADD,RT_F64,one,p.Float(0x1p-25));
  auto fractional=p.Add(IC_TO_I64,RT_I64,y);
  auto trunc=p.Add(IC_TO_I64,RT_I64,p.Float(-1.75));
  auto sign_bit=p.Add(IC_TO_BOOL,RT_I8,negzero);
  auto small=p.Add(IC_TO_BOOL,RT_I8,p.Float(0.125));
  auto nan=p.Add(IC_LESS,RT_I64,p.Float(std::bit_cast<double>(0x7FF8000000000000ULL)),one);
  auto sqr=p.Add(IC_SQR,RT_F64,p.Float(-2.5));
  auto abs=p.Add(IC_ABS,RT_F64,p.Float(-2.5));
  auto abszero=p.Add(IC_ABS,RT_F64,negzero);
  auto rounded_sqr=p.Add(IC_SQR,RT_F64,p.Float(1.0000000000000002));
  auto absnan=p.Add(IC_ABS,RT_F64,p.Float(std::bit_cast<double>(0xFFF8000000000000ULL)));
  p.Run();
  p.FloatValue(add,8.5,"mixed exact floating add");
  p.FloatValue(sub,1.0,"exact floating subtract");
  p.FloatValue(mul,5.0,"exact floating multiply");
  p.FloatValue(div,1.5,"exact floating divide");
  p.FloatValue(mod,1.0,"exact floating remainder");
  p.Value(eq,0,"constant floating equality is bitwise");
  p.Value(req,0,"folded runtime floating equality preserves signed zero");
  p.Value(rne,1,"folded runtime floating inequality preserves signed zero");
  p.Value(nan_eq,1,"equal NaN encodings compare equal");
  p.Value(nan_ne,1,"different NaN encodings compare unequal");
  p.Value(cmp,1,"floating comparison");
  p.FloatValue(neg,-0.0,"floating negation sign");
  p.Value(not_zero,0,"raw floating truth");
  p.Value(to_int,3,"exact float to integer");
  p.FloatValue(to_float,-17.0,"exact integer to float");
  Check(p.code[sqr].code==IC_SQR && p.code[abs].code==IC_ABS &&
        p.code[abszero].code==IC_ABS,"literal math intrinsics retain x87 templates");
  p.Value(fractional,1,"literal conversion truncates toward zero");
  p.Value(trunc,-1,"negative literal conversion truncates toward zero");
  p.Value(sign_bit,1,"literal Boolean tests the sign bit of negative zero");
  p.Value(small,1,"literal Boolean precedes the implicit integer conversion");
  Check(p.code[rounded_sqr].code==IC_SQR && p.code[absnan].code==IC_ABS,
        "floating intrinsics retain rounding and exceptional cases");
  p.FloatValue(rounded,0x1.0000008p0,"literal addition uses the compiler x87 precision");
  p.Value(inexact,0x3FD5555555555555,"literal division rounds at compile time");
  Check(p.code[divzero].code==IC_DIV,"division by zero stays executable");
  p.Value(nan,1,"the LESS template returns carry for an unordered pair");
}

void FloatNegProbe()
{
  struct Pair { uint64_t bits,negated; };
  constexpr Pair pairs[]{
    {0,0x8000000000000000},{0x8000000000000000,0},
    {1,0x8000000000000001},{0x8000000000000001,1},
    {0x3FF0000000000000,0xBFF0000000000000},{0xFFEFFFFFFFFFFFFF,0x7FEFFFFFFFFFFFFF},
    {0xFFF0000000000000,0x7FF0000000000000},{0x7FF0000000000000,0xFFF0000000000000},
    {0x7FF8000000000023,0xFFF8000000000023},{0xFFF8000000000001,0x7FF8000000000001},
    {0x7FF0000000000023,0xFFF8000000000023},{0xFFF0000000000001,0x7FF8000000000001}};
  for (auto pair:pairs) {
    CProbe p;
    auto input=p.Add(IC_IMM_F64,RT_F64,NO_IC,NO_IC,pair.bits);
    auto neg=p.Add(IC_UNARY_MINUS,RT_F64,input);
    auto twice=p.Add(IC_UNARY_MINUS,RT_F64,neg);
    p.Run();
    p.Value(input,pair.bits,"negation preserves the source encoding");
    p.Value(neg,pair.negated,"FCHS after FLD");
    p.Value(twice,pair.negated^(1ULL<<63),"double negation keeps a quiet NaN");
  }
}

void FloatRelationProbe()
{
  // Rank the ordered inputs by hand. Both zeros have rank zero.
  struct Input { uint64_t bits; int rank; };
  constexpr Input inputs[]{
    {0xFFF0000000000000,-3},{0xBFF0000000000000,-2},{0x8000000000000001,-1},
    {0x8000000000000000,0},{0,0},{1,1},{0x3FF0000000000000,2},
    {0x7FF0000000000000,3},{0x7FF8000000000023,4},{0xFFF0000000000001,4}};
  for (auto a:inputs)
    for (auto b:inputs) {
      CProbe p;
      const auto x=p.Add(IC_IMM_F64,RT_F64,NO_IC,NO_IC,a.bits);
      const auto y=p.Add(IC_IMM_F64,RT_F64,NO_IC,NO_IC,b.bits);
      const bool unordered=a.rank==4 || b.rank==4;
      const auto lt=p.Add(IC_LESS,RT_I64,x,y);
      const auto gt=p.Add(IC_GREATER,RT_I64,x,y);
      const auto le=p.Add(IC_LESS_EQU,RT_I64,x,y);
      const auto ge=p.Add(IC_GREATER_EQU,RT_I64,x,y);
      const auto eq=p.Add(IC_EQU_EQU,RT_I64,x,y);
      const auto ne=p.Add(IC_NOT_EQU,RT_I64,x,y);
      p.Run();
      p.Value(lt,unordered || a.rank<b.rank,"F64 less");
      p.Value(gt,unordered || a.rank>b.rank,"F64 greater");
      p.Value(le,!unordered && a.rank<=b.rank,"F64 less or equal");
      p.Value(ge,!unordered && a.rank>=b.rank,"F64 greater or equal");
      p.Value(eq,a.bits==b.bits,"F64 equal encodings");
      p.Value(ne,a.bits!=b.bits,"F64 different encodings");
    }
}

void FloatChainProbe()
{
  CProbe p;
  auto value=p.Add(IC_CALL,RT_F64,NO_IC,0,0,true);
  auto one=p.Float(1.0);
  auto shared=p.Add(IC_ADD,RT_F64,value,one,0,true);
  auto cancel=p.Add(IC_SUB,RT_F64,shared,one,0,true);
  auto sum=p.Add(IC_ADD,RT_F64,shared,p.Float(2.0),0,true);
  p.Run();
  Check(p.code[cancel].code==IC_F64_IDENTITY && p.code[cancel].left==value,
        "cancellation keeps the original binary64 value");
  Check(p.code[sum].code==IC_ADD_CONST && p.code[sum].left==value &&
        p.code[sum].data==std::bit_cast<uint64_t>(3.0),"literal sum uses one operand");
  Check(p.code[shared].code==IC_ADD && p.code[shared].right==one &&
        p.code[one].data==std::bit_cast<uint64_t>(1.0),
        "folding does not modify shared operands");
}

void SegmentProbe()
{
  for (auto op:{IC_FS,IC_GS}) {
    CProbe p;
    auto base=p.Add(op,RT_I64,NO_IC,NO_IC,0,true);
    auto addr=p.Add(IC_ADD,RT_I64,base,p.Int(0x3D0));
    auto field=p.Add(IC_DEREF,RT_I64,addr);
    auto indirect=p.Add(IC_DEREF,RT_I64,field);
    auto index=p.Add(IC_CALL,RT_I64,NO_IC,0);
    auto sum=p.Add(IC_ADD,RT_I64,base,index);
    auto dynamic=p.Add(IC_DEREF,RT_U32,sum);
    auto far=p.Add(IC_ADD,RT_I64,base,p.Int(0x80000000));
    auto wide=p.Add(IC_DEREF,RT_U8,far);
    p.Run();
    auto select=[&](uint32_t i) {return OptSegmentLoad(p.code.data(),p.code[i]);};
    Check(select(base)==op,"plain segment read");
    Check(select(field)==(op==IC_FS?IC_MOV_FS:IC_MOV_GS) &&
          p.code[addr].data==0x3D0 && p.code[field].left==addr,
          "fixed segment load retains the address for stores");
    for (auto i:{indirect,dynamic,wide})
      Check(select(i)==IC_DEREF,"keep a computed or indirect address");
    p.code[field].locked=true;
    Check(select(field)==IC_DEREF,"lock needs the address");
  }
}

void LabelProbe()
{
  CProbe p;
  const auto done=p.Add(IC_LABEL,RT_U0),alias=p.Add(IC_LABEL,RT_U0);
  const auto other=p.Add(IC_LABEL,RT_U0),loop=p.Add(IC_LABEL,RT_U0);
  const auto exit=p.Add(IC_LABEL,RT_U0);
  const auto branch=p.Add(IC_BR_ZERO,RT_U0,p.Int(1),alias);
  const auto skip=p.Add(IC_JMP,RT_U0,NO_IC,done);
  const auto back=p.Add(IC_JMP,RT_U0,NO_IC,loop);
  const auto repeat=p.Add(IC_JMP,RT_U0,NO_IC,other);
  const auto observe=p.Add(IC_JMP,RT_U0,p.Int(42),done);
  const auto jump=p.Add(IC_JMP,RT_U0,NO_IC,exit);
  uint32_t last=NO_IC;
  for (auto i:{branch,jump,alias,skip,exit,observe,other,back,loop,repeat,done}) {
    if (last!=NO_IC) p.code[last].next=i;
    last=i;
  }
  OptLabelLinks(p.code.data(),branch);
  Check(p.code[branch].right==done,"forward conditional through an unconditional jump");
  Check(p.code[jump].right==exit,"keep the value of a folded branch");
  Check(p.code[back].code==IC_END_EXP && p.code[repeat].code==IC_JMP &&
        p.code[repeat].right==loop,"remove the fallthrough and keep the jump cycle");
  Check(p.code[alias].right==NO_IC && p.code[other].right==NO_IC,"release label links");

  CProbe q;
  const auto first=q.Add(IC_LABEL,RT_U0);
  const auto test=q.Add(IC_BR_NOT_ZERO,RT_U0,q.Int(1),first);
  q.code[test].next=first;
  last=first;
  for (unsigned i=0;i<4096;i++) {
    auto label=q.Add(IC_LABEL,RT_U0);
    q.code[last].next=label;
    last=label;
  }
  OptLabelLinks(q.code.data(),test);
  Check(q.code[test].right==last,"coalesce adjacent labels without recursive descent");
  OptLabelLinks(q.code.data(),test);
  Check(q.code[test].right==last,"repeat forwarding after a second layout");

  CProbe r;
  auto outer=r.Add(IC_LABEL,RT_U0),inner=r.Add(IC_LABEL,RT_U0);
  auto end_case=r.Add(IC_JMP,RT_U0,NO_IC,inner);
  auto end_if=r.Add(IC_JMP,RT_U0,NO_IC,outer);
  auto otherwise=r.Add(IC_END_EXP,RT_U0,r.Int(4));
  r.code[end_case].next=inner;
  r.code[inner].next=end_if;
  r.code[end_if].next=otherwise;
  r.code[otherwise].next=outer;
  OptLabelLinks(r.code.data(),end_case);
  Check(r.code[end_case].code==IC_END_EXP && r.code[end_if].right==outer,
        "drop a final break before forwarding the enclosing jump");

  CProbe s;
  const auto brk=s.Add(IC_LABEL,RT_U0);
  auto first_break=s.Add(IC_JMP,RT_U0,NO_IC,brk);
  last=first_break;
  for (unsigned i=0;i<512;i++) {
    auto entry=s.Add(IC_LABEL,RT_U0);
    auto jump=s.Add(IC_JMP,RT_U0,NO_IC,brk);
    s.code[last].next=entry;
    s.code[entry].next=jump;
    last=jump;
  }
  auto body=s.Add(IC_END_EXP,RT_U0,s.Int(1));
  s.code[last].next=body;
  s.code[body].next=brk;
  OptLabelLinks(s.code.data(),first_break);
  unsigned jumps=0;
  for (auto i=first_break;i!=NO_IC;i=s.code[i].next)
    jumps+=s.code[i].code==IC_JMP;
  Check(jumps==1 && s.code[last].code==IC_JMP && s.code[last].right==brk,
        "successive empty switch cases keep only the last break");
}

void ControlProbe()
{
  CProbe p;
  auto one=p.Int(1),two=p.Int(2),zero=p.Int(0),eight=p.Int(8),
       u=p.Int(8,RT_U64);
  auto dyn=p.Add(IC_CALL,RT_I64,NO_IC,0,0,true);
  auto sum=p.Add(IC_ADD,RT_I64,dyn,two,0,true);
  auto product=p.Add(IC_MUL,RT_I64,eight,dyn,0,true);
  auto shift=p.Add(IC_SHR,RT_I64,dyn,two,0,true);
  auto shift_chain=p.Add(IC_SHR,RT_I64,shift,p.Int(62),0,true);
  auto shift_typed=p.Add(IC_SHR,RT_U64,dyn,u,0,true);
  auto shift_typed_chain=p.Add(IC_SHR,RT_U64,shift_typed,one,0,true);
  auto shift_compare=p.Add(IC_LESS,RT_I64,shift_typed,zero,0,true);
  auto shift_opposite=p.Add(IC_SHL,RT_I64,shift,one,0,true);
  auto udyn=p.Add(IC_CALL,RT_U64,NO_IC,0,0,true);
  auto divide=p.Add(IC_DIV,RT_U64,udyn,u,0,true);
  auto signed_divide=p.Add(IC_DIV,RT_I64,dyn,eight,0,true);
  auto divide_one=p.Add(IC_DIV,RT_I64,dyn,one,0,true);
  auto divide_other=p.Add(IC_DIV,RT_I64,dyn,p.Int(3),0,true);
  auto remainder=p.Add(IC_MOD,RT_U64,udyn,eight,0,true);
  auto remainder_wide=p.Add(IC_MOD,RT_U64,udyn,p.Int(uint64_t{1}<<63,RT_U64),0,true);
  auto remainder_one=p.Add(IC_MOD,RT_U64,udyn,one,0,true);
  auto remainder_signed=p.Add(IC_MOD,RT_I64,dyn,eight,0,true);
  auto remainder_other=p.Add(IC_MOD,RT_U64,udyn,p.Int(3),0,true);
  auto effect=p.Add(IC_MUL,RT_I64,dyn,zero,0,true);
  auto eager=p.Add(IC_AND_AND,RT_I64,zero,dyn,0,true);
  auto c1=p.Add(IC_LESS,RT_I64,one,two);
  auto c2=p.Add(IC_LESS,RT_I64,c1,dyn,0,true,true);
  auto jump=p.Add(IC_BR_ZERO,RT_U0,zero,99);
  auto never=p.Add(IC_BR_ZERO,RT_U0,one,99);
  auto store=p.Add(IC_ASSIGN,RT_I64,dyn,sum,0,true);
  p.Run();
  Check(p.code[sum].code==IC_ADD_CONST && p.code[sum].data==2 &&
        p.code[sum].left==dyn,"add immediate");
  Check(p.code[product].code==IC_SHL_CONST && p.code[product].data==3 &&
        p.code[product].left==dyn,"power of two multiply");
  Check(p.code[shift].code==IC_SHR_CONST && p.code[shift].data==2,
        "constant shift");
  Check(p.code[shift_chain].code==IC_SHR_CONST &&
        p.code[shift_chain].data==64 && p.code[shift_chain].left==dyn,
        "adjacent shifts add their literal counts");
  Check(p.code[shift_typed_chain].code==IC_SHR_CONST &&
        p.code[shift_typed_chain].data==9 && p.code[shift_typed_chain].left==dyn &&
        p.code[shift_typed_chain].right==NO_IC &&
        p.code[shift_typed_chain].type==RT_I64,
        "a literal count does not change the shifted value's type");
  Check(p.code[shift_compare].cmp_unsigned && p.code[shift_typed].type==RT_I64,
        "comparison keeps the earlier unsigned flag");
  Check(p.code[shift_opposite].code==IC_SHL_CONST &&
        p.code[shift_opposite].left==shift,"opposite directions stay separate");
  Check(p.code[divide].code==IC_SHR_CONST && p.code[divide].data==3 &&
        p.code[signed_divide].code==IC_SHR_CONST &&
        p.code[signed_divide].data==3 && p.code[signed_divide].left==dyn,
        "signed and unsigned division by powers of two");
  Check(p.code[divide_one].code==IC_HOLYC_TYPECAST &&
        p.code[divide_one].left==dyn && p.code[divide_one].right==NO_IC &&
        p.code[divide_other].code==IC_DIV,
        "division by one keeps the operand and other divisors keep division");
  Check(p.code[remainder].code==IC_AND && p.code[remainder].left==udyn &&
        p.code[remainder].right==NO_IC && p.code[remainder].data==7 &&
        p.code[eight].data==8,"unsigned remainder keeps its own mask");
  Check(p.code[remainder_wide].code==IC_AND &&
        p.code[remainder_wide].data==INT64_MAX &&
        p.code[remainder_one].code==IC_AND && p.code[remainder_one].data==0,
        "unsigned remainder mask supports both ends of the range");
  Check(p.code[remainder_signed].code==IC_MOD &&
        p.code[remainder_other].code==IC_MOD,"other remainder instructions");
  Check(p.code[effect].code==IC_MUL && p.code[eager].code==IC_AND_AND &&
        p.code[dyn].code==IC_CALL && p.code[store].code==IC_ASSIGN,
        "effectful operands and stores retained");
  Check(p.code[c1].code==IC_LESS && p.code[c1].right==two &&
        p.code[c2].chain,"chained comparison retains middle operand");
  Check(p.code[jump].code==IC_JMP && p.code[jump].right==99 &&
        p.code[jump].left==zero,"always taken branch");
  Check(p.code[never].code==IC_END_EXP && p.code[never].right==NO_IC &&
        p.code[never].left==one,"never taken branch");
}

void AdditiveIdentityProbe()
{
  for (auto type : {RT_I8,RT_U8,RT_I16,RT_U16,RT_I32,RT_U32,RT_I64,RT_U64})
    for (auto op : {IC_ADD,IC_SUB})
      for (bool literal_left : {false,true}) {
        CProbe p;
        auto value=p.Add(IC_CALL,type,NO_IC,0,0,true);
        auto zero=p.Int(0);
        auto result=p.Add(op,RT_I64,literal_left?zero:value,
                           literal_left?value:zero,0,true);
        auto shift=p.Add(IC_SHR,RT_I64,result,p.Int(1),0,true);
        p.Run();
        if (literal_left && op==IC_SUB) {
          Check(p.code[result].code==IC_SUB,
                "zero minus a value remains subtraction");
          continue;
        }
        Check(p.code[result].code==IC_HOLYC_TYPECAST &&
              p.code[result].left==value && p.code[result].right==NO_IC &&
              p.code[result].type==type,
              "addition and subtraction identities retain the operand type");
        Check(p.code[shift].type==type && p.code[value].code==IC_CALL,
              "identity shifts retain signedness and the call");
      }
}
void MultiplyIdentityProbe()
{
  for (auto type : {RT_I8,RT_U8,RT_I16,RT_U16,RT_I32,RT_U32,RT_I64,RT_U64})
    for (bool literal_left : {false,true}) {
      CProbe p;
      auto value=p.Add(IC_CALL,type,NO_IC,0,0,true);
      auto one=p.Int(1);
      auto product=p.Add(IC_MUL,RT_I64,literal_left?one:value,
                          literal_left?value:one,0,true);
      p.code[product].grouped=true;
      p.Run();
      Check(p.code[product].code==IC_HOLYC_TYPECAST &&
            p.code[product].left==value && p.code[product].right==NO_IC &&
            p.code[product].type==type,
            "multiplication by one retains the value and its type");
      Check(p.code[product].runtime && p.code[product].grouped &&
            p.code[value].code==IC_CALL,
            "multiplication identity retains effects and grouping");
    }
}

void FloatPrecisionProbe()
{
  uint16_t saved;
  asm volatile("fnstcw %0" : "=m"(saved));
  for (uint16_t precision : {0,0x200,0x300}) {
    CProbe p;
    auto pi=p.Float(3.14159265358979323846),two=p.Float(2.0);
    auto product=p.Add(IC_MUL,RT_F64,pi,two);
    auto one=p.Float(1.0);
    auto sum=p.Add(IC_ADD,RT_F64,one,p.Float(0x1p-25));
    auto large=p.Float(0x1p1023),small=p.Float(0x1p-1022);
    auto overflow=p.Add(IC_MUL,RT_F64,large,two);
    auto underflow=p.Add(IC_MUL,RT_F64,small,p.Float(0.25));
    const uint16_t word=(saved&~0xF00)|precision|0x20;
    asm volatile("fldcw %0" : : "m"(word));
    p.Run();
    asm volatile("fnclex; fldcw %0" : : "m"(saved));
    const uint64_t expected=precision?0x401921FB54442D18:0x401921FB60000000;
    p.Value(product,expected,"constant floating product uses compile-time precision");
    p.Value(sum,precision?0x3FF0000008000000:0x3FF0000000000000,
            "constant floating sum uses compile-time precision");
    Check(p.code[overflow].code==IC_MUL && p.code[underflow].code==IC_MUL,
          "floating products outside the normal range stay executable");
  }
}
}

int main()
{
  try {
    IntegerProbe();
    FloatProbe();
    FloatNegProbe();
    FloatRelationProbe();
    FloatPrecisionProbe();
    FloatChainProbe();
    SegmentProbe();
    LabelProbe();
    ControlProbe();
    MultiplyIdentityProbe();
    AdditiveIdentityProbe();
    std::cout<<"OptPass012: "<<checks<<" checks passed\n";
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
}
