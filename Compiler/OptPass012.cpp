#include "CompilerA.hpp"

extern "C" uint64_t F64MulBits(uint64_t a,uint64_t b);
extern "C" uint64_t F64AddBits(uint64_t a,uint64_t b);
extern "C" uint64_t F64DivBits(uint64_t a,uint64_t b);

// The parser already establishes the typed expression links (pass zero in
// the reference). Passes one and two simplify the indexed operand trees.
static bool OptImmediate(const CIntermediateCode &node)
{
  return node.code==IC_IMM_I64 || node.code==IC_IMM_F64;
}

static bool OptF64ZeroCmp(const CIntermediateCode &value,const CIntermediateCode &zero)
{
  return value.code==IC_DEREF && value.type==RT_F64 && OptImmediate(zero) && !zero.data;
}

static void OptSetImmediate(CIntermediateCode &node,uint64_t bits)
{
  // Keep the parser's type, class, grouping and runtime provenance. In
  // particular a narrow arithmetic result is not a narrow memory load.
  node.code=node.type==RT_F64?IC_IMM_F64:IC_IMM_I64;
  node.data=bits;
  node.left=node.right=NO_IC;
}

static uint64_t OptShiftRight(uint64_t value,uint64_t count,bool uns)
{
  count&=63;
  if (!count || uns || !(value>>63))
    return value>>count;
  return (value>>count) | (~uint64_t{0}<<(64-count));
}

template <class T> static bool OptCompare(CICode op,T a,T b)
{
  switch (op) {
    case IC_EQU_EQU: return a==b;
    case IC_NOT_EQU: return a!=b;
    case IC_LESS: return a<b;
    case IC_GREATER_EQU: return a>=b;
    case IC_GREATER: return a>b;
    case IC_LESS_EQU: return a<=b;
    default: return false;
  }
}

bool OptIntBinary(CICode op,uint64_t a,uint64_t b,bool uns,uint64_t &res)
{
  switch (op) {
    case IC_ADD: res=a+b; break;
    case IC_SUB: res=a-b; break;
    case IC_MUL: res=a*b; break;
    case IC_AND: res=a&b; break;
    case IC_OR: res=a|b; break;
    case IC_XOR: res=a^b; break;
    case IC_SHL: res=a<<(b&63); break;
    case IC_SHR: res=OptShiftRight(a,b,uns); break;
    case IC_DIV:
    case IC_MOD:
      // IDIV faults must still occur when this expression is executed.
      if (!b || (!uns && a==(uint64_t{1}<<63) && b==UINT64_MAX))
        return false;
      if (uns)
        res=op==IC_DIV?a/b:a%b;
      else
        res=op==IC_DIV?int64_t(a)/int64_t(b):int64_t(a)%int64_t(b);
      break;
    default:
      if (!ICIsComparison(op))
        return false;
      res=uns?OptCompare(op,a,b):OptCompare(op,int64_t(a),int64_t(b));
  }
  return true;
}

// Leave exceptional and denormal operations to the back end.
struct COptF64
{
  uint64_t sig;
  int exp;
  bool neg;
};

static constexpr uint64_t F64_SIGN=uint64_t{1}<<63,
                          F64_FRAC=(uint64_t{1}<<52)-1;

static bool OptF64Decode(uint64_t bits,COptF64 &n)
{
  unsigned exp=(bits>>52)&0x7FF;
  if (exp==0x7FF || (!exp && (bits&F64_FRAC)))
    return false;
  n={exp?((uint64_t{1}<<52)|(bits&F64_FRAC)):0,
     exp?int(exp)-1023-52:0,bool(bits&F64_SIGN)};
  return true;
}

static bool OptF64Pack(unsigned __int128 sig,int exp,bool neg,uint64_t &bits,
                       unsigned precision=53)
{
  if (!sig) {
    bits=neg?F64_SIGN:0;
    return true;
  }
  // FILD/FSTP conversion uses the full binary64 destination precision.
  // Arithmetic callers can require an exact result at single precision.
  while (sig>(uint64_t{1}<<precision)-1) {
    if (sig&1)
      return false;
    sig>>=1;
    exp++;
  }
  auto n=uint64_t(sig);
  while (n<(uint64_t{1}<<52)) {
    n<<=1;
    exp--;
  }
  exp+=52;
  if (exp< -1022 || exp>1023)
    return false;
  bits=(neg?F64_SIGN:0) | (uint64_t(exp+1023)<<52) | (n&F64_FRAC);
  return true;
}

static bool OptF64Mul(uint64_t a,uint64_t b,const COptF64 &x,const COptF64 &y,
                      uint64_t &res)
{
  auto sig=static_cast<unsigned __int128>(x.sig)*y.sig;
  const int exp=x.exp+y.exp;
  if (OptF64Pack(sig,exp,x.neg!=y.neg,res,24))
    return true;
  // OptPass012.HC evaluates literal products at compile time. Stay within
  // the normal binary64 range and use the compiler task's x87 control word.
  const int exponent=exp+2*52;
  uint16_t control;
  asm volatile("fnstcw %0" : "=m"(control));
  if (exponent< -1022 || exponent>1021 || !(control&0x20))
    return false;
  res=F64MulBits(a,b);
  return true;
}

static bool OptToF64(const CIntermediateCode &node,uint64_t &bits)
{
  if (node.type==RT_F64) {
    bits=node.data;
    return true;
  }
  // The current back end uses FILD of a signed 64-bit stack slot.
  bool neg=node.data>>63;
  return OptF64Pack(neg?uint64_t{0}-node.data:node.data,0,neg,bits);
}

static bool OptToI64(const CIntermediateCode &node,uint64_t &bits)
{
  bits=node.data;
  if (node.type!=RT_F64)
    return IsInt(node.type);
  COptF64 n;
  if (!OptF64Decode(bits,n))
    return false;
  if (!n.sig) {
    bits=0;
    return true;
  }
  if (n.exp>=0) {
    if (n.exp>11 || n.sig>((n.neg?F64_SIGN:F64_SIGN-1)>>n.exp))
      return false;
    bits=n.sig<<n.exp;
  } else {
    if (n.exp<=-64 || (n.sig&((uint64_t{1}<<-n.exp)-1)))
      return false;
    bits=n.sig>>-n.exp;
  }
  if (n.neg)
    bits=uint64_t{0}-bits;
  return true;
}

static bool OptF64Rounded(CICode op,uint64_t a,uint64_t b,uint64_t &bits)
{
  uint16_t control;
  asm volatile("fnstcw %0" : "=m"(control));
  // Arithmetic and the binary64 store may round, overflow or underflow.
  if ((control&0x38)!=0x38)
    return false;
  bits=op==IC_DIV?F64DivBits(a,b):F64AddBits(a,op==IC_SUB?b^F64_SIGN:b);
  return true;
}

static bool OptF64Binary(const CIntermediateCode &node,uint64_t a,uint64_t b,
                         uint64_t &res)
{
  auto op=node.code;
  // OptPass012.HC compares the encoded values for F64 equality.
  if (op==IC_EQU_EQU || op==IC_NOT_EQU ||
      op==IC_AND || op==IC_OR || op==IC_XOR || op==IC_SHL || op==IC_SHR)
    return OptIntBinary(op,a,b,false,res);
  COptF64 x,y;
  if (!OptF64Decode(a,x) || !OptF64Decode(b,y))
    return false;
  if (ICIsComparison(op)) {
    // Binary64 order agrees with the magnitude field, reversed for negatives.
    auto key=[](uint64_t bits) {
      if (!(bits&~F64_SIGN)) bits=0;
      return bits&F64_SIGN?~bits:bits|F64_SIGN;
    };
    res=OptCompare(op,key(a),key(b));
    return true;
  }
  if (op==IC_MUL)
    return OptF64Mul(a,b,x,y,res);
  if (op==IC_DIV) {
    if (!y.sig) return false;
    while (!(y.sig&1)) {
      y.sig>>=1;
      y.exp++;
    }
    if (!(x.sig%y.sig) && OptF64Pack(x.sig/y.sig,x.exp-y.exp,x.neg!=y.neg,res,24))
      return true;
    return OptF64Rounded(op,a,b,res);
  }
  if (op==IC_ADD || op==IC_SUB)
    return OptF64Rounded(op,a,b,res);
  if (op==IC_MOD && y.sig) {
    if (!x.sig) { res=a; return true; }
    int exp=x.exp<y.exp?x.exp:y.exp;
    if (x.exp-exp>10 || y.exp-exp>10)
      return false;
    auto p=x.sig<<(x.exp-exp),q=y.sig<<(y.exp-exp);
    return OptF64Pack(p%q,exp,x.neg,res,24);
  }
  return false;
}

static bool OptFold(CIntermediateCode &node,const CIntermediateCode &left,
                    const CIntermediateCode *right,uint64_t &res)
{
  auto op=node.code;
  auto a=left.data;
  if (!OptImmediate(left) || !TypeSize(node.type))
    return false;
  switch (op) {
    case IC_HOLYC_TYPECAST: res=a; return true;
    case IC_TO_I64: return OptToI64(left,res);
    case IC_TO_F64: return OptToF64(left,res);
    case IC_NOT: res=!a; return true;
    case IC_COM: res=~a; return true;
    case IC_UNARY_MINUS:
      res=left.type==RT_F64?a^F64_SIGN:uint64_t{0}-a;
      return true;
    case IC_SQR_I64: case IC_SQR_U64:
      if (!OptToI64(left,a)) return false;
      res=a*a;
      return true;
    case IC_TO_BOOL: case IC_TOUPPER:
    case IC_ABS_I64: case IC_SIGN_I64:
    case IC_BSF: case IC_BSR:
      if (!IsInt(left.type)) return false;
      switch (op) {
        case IC_TO_BOOL: res=!!a; break;
        case IC_TOUPPER: res=a>='a' && a<='z'?a-32:a; break;
        case IC_ABS_I64: res=a>>63?uint64_t{0}-a:a; break;
        case IC_SIGN_I64: res=a>>63?UINT64_MAX:!!a; break;
        case IC_BSF: res=a?uint64_t(__builtin_ctzll(a)):UINT64_MAX; break;
        default: res=a?uint64_t(63-__builtin_clzll(a)):UINT64_MAX; break;
      }
      return true;
    case IC_ABS: case IC_SQR: {
      COptF64 value;
      if (!OptToF64(left,a) || !OptF64Decode(a,value)) return false;
      if (op==IC_ABS) {
        res=a&~F64_SIGN;
        return true;
      }
      return OptF64Pack(static_cast<unsigned __int128>(value.sig)*value.sig,
                        value.exp*2,false,res,24);
    }
    default: break;
  }
  if (!right || !OptImmediate(*right))
    return false;
  auto b=right->data;
  if (op==IC_AND_AND || op==IC_OR_OR || op==IC_XOR_XOR) {
    res=op==IC_AND_AND?(a && b):op==IC_OR_OR?(a || b):bool(a)!=bool(b);
    return true;
  }
  if (op>=IC_MIN_I64 && op<=IC_MAX_U64) {
    if (!OptToI64(left,a) || !OptToI64(*right,b)) return false;
    bool choose=op==IC_MIN_I64?int64_t(a)<int64_t(b):
                op==IC_MAX_I64?int64_t(a)>int64_t(b):
                op==IC_MIN_U64?a<b:a>b;
    res=choose?a:b;
    return true;
  }
  if (left.type==RT_F64 || right->type==RT_F64)
    return OptToF64(left,a) && OptToF64(*right,b) && OptF64Binary(node,a,b,res);
  return OptIntBinary(op,a,b,IsUnsigned(left.type)||IsUnsigned(right->type),res);
}

struct COptF64Literal
{
  uint64_t bits;
  uint32_t value;
  CICode op;
  bool literal_on_left=false;
};

// OptFixupBinaryOp1 promotes integer literals before OptPass012.HC tries to
// combine them. Keep the combined value on the current node because other
// indexed operands can still refer to the old literal.
static bool OptF64Literal(const CIntermediateCode *code,uint32_t i,COptF64Literal &literal)
{
  const auto &node=code[i];
  if (node.type!=RT_F64 || node.left>=i)
    return false;
  switch (node.code) {
    case IC_ADD_CONST: case IC_SUB_CONST: case IC_F64_SUBR_CONST:
    case IC_F64_MUL_CONST:
      literal={node.data,node.left,node.code};
      return true;
    case IC_ADD: case IC_SUB: case IC_MUL:
      break;
    default:
      return false;
  }
  if (node.right>=i)
    return false;
  auto left=ICF64Value(code,node.left),right=ICF64Value(code,node.right);
  if ((code[left].type==RT_F64 || IsInt(code[left].type)) && OptImmediate(code[right])) {
    literal.value=left;
    literal.op=node.code==IC_ADD?IC_ADD_CONST:
               node.code==IC_SUB?IC_SUB_CONST:IC_F64_MUL_CONST;
    return OptToF64(code[right],literal.bits);
  }
  if ((code[right].type==RT_F64 || IsInt(code[right].type)) && OptImmediate(code[left])) {
    literal.value=right;
    literal.op=node.code==IC_ADD?IC_ADD_CONST:
               node.code==IC_SUB?IC_F64_SUBR_CONST:IC_F64_MUL_CONST;
    literal.literal_on_left=true;
    return OptToF64(code[left],literal.bits);
  }
  return false;
}

static void OptF64LiteralSet(CIntermediateCode *code,uint32_t i,const COptF64Literal &literal)
{
  auto &node=code[i];
  if (literal.op==IC_F64_IDENTITY && IsInt(code[literal.value].type))
    node.code=IC_F64_PROMOTE;
  else
    node.code=literal.op;
  node.data=literal.bits;
  node.left=literal.value;
  node.right=NO_IC;
}

static void OptF64Chain(CIntermediateCode *code,uint32_t i)
{
  COptF64Literal outer,inner;
  if (!OptF64Literal(code,i,outer) || outer.op==IC_F64_SUBR_CONST)
    return;

  constexpr uint64_t one=0x3FF0000000000000;
  const bool product=outer.op==IC_F64_MUL_CONST;
  if (product && outer.literal_on_left)
    return;
  if (outer.bits==(product?one:0)) {
    outer.op=IC_F64_IDENTITY;
    OptF64LiteralSet(code,i,outer);
    return;
  }

  if (!OptF64Literal(code,outer.value,inner) ||
      product!=(inner.op==IC_F64_MUL_CONST))
    return;
  COptF64 a,b;
  if (!OptF64Decode(inner.bits,a) || !OptF64Decode(outer.bits,b))
    return;
  uint64_t bits;
  if (product) {
    // The reference leaves an actual multiply when a combined factor is one.
    if (!OptF64Mul(inner.bits,outer.bits,a,b,bits))
      return;
  } else {
    const bool subtract=(outer.op==IC_SUB_CONST)!=(inner.op==IC_SUB_CONST);
    if (!OptF64Rounded(subtract?IC_SUB:IC_ADD,inner.bits,outer.bits,bits))
      return;
    if (!bits && inner.op!=IC_F64_SUBR_CONST && code[inner.value].type==RT_F64)
      inner.op=IC_F64_IDENTITY;
  }
  inner.bits=bits;
  OptF64LiteralSet(code,i,inner);
}

CICode OptSegmentLoad(const CIntermediateCode *code,const CIntermediateCode &load)
{
  // OptPass012.HC folds FS/GS, IMM, ADD and DEREF. Keep the address
  // tree intact for stores and address-taking in the indexed IR.
  if (load.code!=IC_DEREF || load.local_reg || load.locked ||
      load.left==NO_IC || !TypeSize(load.type))
    return load.code;
  const auto &addr=code[load.left];
  if (addr.code!=IC_ADD_CONST || addr.left>=load.left ||
      addr.data!=uint64_t(int64_t(int32_t(addr.data))))
    return load.code;
  switch (code[addr.left].code) {
    case IC_FS: return IC_MOV_FS;
    case IC_GS: return IC_MOV_GS;
    default: return load.code;
  }
}

static void OptStrength(CIntermediateCode &node,const CIntermediateCode *code)
{
  const auto &left=code[node.left],&right=code[node.right];
  if (!IsInt(left.type) || !IsInt(right.type))
    return;
  bool lconst=left.code==IC_IMM_I64,rconst=right.code==IC_IMM_I64;
  if (lconst && !rconst && (node.code==IC_ADD || node.code==IC_MUL)) {
    auto tmp=node.left;
    node.left=node.right;
    node.right=tmp;
    rconst=true;
  }
  if (!rconst)
    return;
  uint64_t n=code[node.right].data;
  switch (node.code) {
    case IC_ADD:
    case IC_SUB:
      if (n==uint64_t(int64_t(int32_t(n)))) {
        node.code=node.code==IC_ADD?IC_ADD_CONST:IC_SUB_CONST;
        node.data=n;
      }
      break;
    case IC_SHL:
    case IC_SHR:
      node.code=node.code==IC_SHL?IC_SHL_CONST:IC_SHR_CONST;
      node.data=n;
      break;
    case IC_MUL:
    case IC_DIV:
      if (n && !(n&(n-1))) {
        if (node.code==IC_DIV && n==1) {
          node.type=left.type;
        } else {
          node.code=node.code==IC_MUL?IC_SHL_CONST:IC_SHR_CONST;
          node.data=__builtin_ctzll(n);
        }
      }
      break;
    default: break;
  }
}

// The reference revisits immediate shifts as unary operations after its
// first pass. Comparison flags have already recorded unsigned operands.
void OptPass02(CIntermediateCode *code,uint32_t count)
{
  for (uint32_t i=0;i<count;i++) {
    auto &node=code[i];
    if (node.left>=i || !IsInt(code[node.left].type))
      continue;
    const auto &left=code[node.left];
    if (node.code==IC_SHL_CONST || node.code==IC_SHR_CONST) {
      node.type=left.type;
      node.right=NO_IC;
      if (left.code==node.code && left.left<node.left) {
        node.data+=left.data;
        node.left=left.left;
      }
      continue;
    }
    if (node.right>=i || (node.cls && node.cls->ptr_stars_cnt))
      continue;
    const auto &right=code[node.right];
    if (!IsInt(right.type))
      continue;
    switch (node.code) {
      case IC_DIV:
        if (right.code==IC_IMM_I64 && right.data==1) {
          node.code=IC_HOLYC_TYPECAST;
          node.type=left.type;
          node.right=NO_IC;
          break;
        }
        [[fallthrough]];
      case IC_MOD: case IC_ADD: case IC_SUB: case IC_MUL:
      case IC_ADD_CONST: case IC_SUB_CONST:
      case IC_AND: case IC_OR: case IC_XOR: case IC_SHL: case IC_SHR:
        node.type=left.type>right.type?left.type:right.type;
        if (node.code==IC_MOD && IsUnsigned(node.type) && right.code==IC_IMM_I64 &&
            right.data && !(right.data&(right.data-1))) {
          node.code=IC_AND;
          // Keep the mask here so other expressions can use the divisor.
          node.right=NO_IC;
          node.data=right.data-1;
        }
        break;
      default:
        break;
    }
  }
}

// IC_LABEL has no right operand. Use that slot for CCodeMisc.fwd until
// all the branch destinations have been resolved, then release it.
static uint32_t OptLabelFwd(CIntermediateCode *code,uint32_t label)
{
  auto dst=label;
  while (code[dst].right!=NO_IC)
    dst=code[dst].right;
  while (label!=dst) {
    const auto next=code[label].right;
    code[label].right=dst;
    label=next;
  }
  return dst;
}

void OptLabelLinks(CIntermediateCode *code,uint32_t first)
{
  // Labels are allocated before their statements. Walk execution order
  // so a for-loop step or a nested switch can point backward in the array.
  for (auto i=first;i!=NO_IC;i=code[i].next) {
    if (code[i].code!=IC_LABEL || code[i].next==NO_IC)
      continue;
    auto dst=code[i].next;
    const auto &next=code[dst];
    if (next.code==IC_JMP && next.left==NO_IC)
      dst=next.right;
    else if (next.code!=IC_LABEL)
      continue;
    // Two labels can form a loop. Leave one as the actual jump target.
    dst=OptLabelFwd(code,dst);
    if (dst!=i)
      code[i].right=dst;
  }
  for (auto i=first;i!=NO_IC;i=code[i].next) {
    auto &node=code[i];
    switch (node.code) {
      case IC_JMP:
        // Empty cases can all break to the same exit. Compare the forwarded
        // destinations so only the last case needs a jump.
        if (node.left==NO_IC && node.next!=NO_IC && code[node.next].code==IC_LABEL &&
            OptLabelFwd(code,node.next)==OptLabelFwd(code,node.right)) {
          node.code=IC_END_EXP;
          node.right=NO_IC;
          break;
        }
        [[fallthrough]];
      case IC_BR_ZERO: case IC_BR_NOT_ZERO: case IC_SUB_CALL:
        node.right=OptLabelFwd(code,node.right);
        break;
      default:
        break;
    }
  }
  for (auto i=first;i!=NO_IC;i=code[i].next)
    if (code[i].code==IC_LABEL)
      code[i].right=NO_IC;
}

void OptPass01(CIntermediateCode *code,uint32_t count)
{
  // A chained comparison needs the preceding comparison's right operand
  // still in RCX. Keep those comparison nodes intact.
  for (uint32_t i=0;i<count;i++)
    if (code[i].chain && code[i].left<i)
      code[code[i].left].cmp_link=true;

  // Expression children precede their parents. Do not walk the other fields
  // as links: e.g. IC_CALL.right is an argument count, IC_STR_CONST.left is
  // a byte count, and statement .right fields can be forward labels.
  for (uint32_t i=0;i<count;i++) {
    auto &node=code[i];
    if (node.left>=i)
      continue;
    if (ICIsComparison(node.code) && node.right<i) {
      auto left=node.chain?code[node.left].right:node.left;
      if (left<i)
        node.cmp_unsigned=IsUnsigned(code[left].type) ||
                          IsUnsigned(code[node.right].type);
    }
    if (node.chain || node.cmp_link)
      continue;
    const auto &left=code[node.left];
    if (node.code==IC_BR_ZERO || node.code==IC_BR_NOT_ZERO) {
      if (OptImmediate(left)) {
        bool taken=(node.code==IC_BR_ZERO)==!left.data;
        node.code=taken?IC_JMP:IC_END_EXP;
        if (!taken) node.right=NO_IC;
      }
      continue;
    }
    switch (node.code) {
      case IC_HOLYC_TYPECAST: case IC_TO_I64: case IC_TO_F64:
      case IC_NOT: case IC_COM: case IC_UNARY_MINUS: case IC_SQR_I64:
      case IC_SQR_U64: case IC_ABS: case IC_SQR:
      case IC_TO_BOOL: case IC_TOUPPER: case IC_ABS_I64: case IC_SIGN_I64:
      case IC_BSF: case IC_BSR:
      case IC_MIN_I64: case IC_MAX_I64: case IC_MIN_U64: case IC_MAX_U64:
      case IC_ADD: case IC_SUB: case IC_MUL: case IC_DIV: case IC_MOD:
      case IC_AND: case IC_OR: case IC_XOR: case IC_SHL: case IC_SHR:
      case IC_AND_AND: case IC_OR_OR: case IC_XOR_XOR:
      case IC_EQU_EQU: case IC_NOT_EQU: case IC_LESS: case IC_GREATER_EQU:
      case IC_GREATER: case IC_LESS_EQU: {
        uint64_t bits;
        auto *right=node.right<i?&code[node.right]:nullptr;
        if (OptFold(node,left,right,bits))
          OptSetImmediate(node,bits);
        else if (right) {
          // OptFixupBinaryOp1 compares the signed bits of a loaded F64
          // for < and >= against positive zero outside a comparison chain.
          if ((node.code==IC_LESS || node.code==IC_GREATER_EQU) &&
              i+1<count && code[i+1].code!=IC_AND_AND)
            node.cmp_f64_zero=OptF64ZeroCmp(code[ICF64Value(code,node.left)],
                                            code[ICF64Value(code,node.right)]) ||
                              OptF64ZeroCmp(code[ICF64Value(code,node.right)],
                                            code[ICF64Value(code,node.left)]);
          if (node.type==RT_F64)
            OptF64Chain(code,i);
          else
            OptStrength(node,code);
        }
        break;
      }
      default: break;
    }
  }
}
