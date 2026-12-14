#include "CompilerB.hpp"

bool ICBranchMemory(CCodeOut &out,const CIntermediateCode *code,
                    const CIntermediateCode &node,CBranchMemory &mem,unsigned suffix)
{
  if (DirectAddress(code,node,mem.address)) {
    mem.symbol=nullptr;
    return true;
  }
  if (node.code!=IC_DEREF || node.local_reg || node.address.index!=NO_IC)
    return false;
  const auto base=node.address.valid?node.address.base:node.left;
  if (base==NO_IC)
    return false;
  const auto *symbol=RipSymbol(code,base,out.AOT());
  if (!symbol || !out.RipAddressable(symbol,node.address.disp,suffix))
    return false;
  mem={{CMEM_RIP,16,0,node.address.disp},symbol};
  return true;
}

void ICBranchMemOp(CCodeOut &out,CMemOp op,CRawType type,const CBranchMemory &mem,
                    uint8_t reg,unsigned suffix)
{
  const auto &addr=mem.address;
  if (!mem.symbol)
    out.Memory(op,type,addr.base,addr.index,addr.shift,addr.disp,reg);
  else if (!out.RipMemory(op,type,mem.symbol,addr.disp,reg,suffix))
    out.failed=true;
}

bool ICCmpAndBranch(CCodeOut &out,const CIntermediateCode *code,
                    CIntermediateCode &branch,const CIntermediateCode &cmp)
{
  const auto &left=code[cmp.left],&right=code[cmp.right];
  const auto r1=ICLocalReg(left),r2=ICLocalReg(right);
  CBranchMemory lhs,rhs;
  if ((!r1 && !ICBranchMemory(out,code,left,lhs)) ||
      (!r2 && !ICBranchMemory(out,code,right,rhs)))
    return false;

  if (!r2 && TypeSize(right.type)==8) {
    if (!r1)
      ICBranchMemOp(out,CMemOp::Load,left.type,lhs);
    ICBranchMemOp(out,CMemOp::CmpRegMem,right.type,rhs,r1);
  } else {
    // BackB.HC loads a narrow memory RHS into RAX first. GetRAX can
    // observe that value on either side of the branch.
    if (!r2)
      ICBranchMemOp(out,CMemOp::Load,right.type,rhs);
    if (!r1 && TypeSize(left.type)==8)
      ICBranchMemOp(out,CMemOp::CmpMemReg,left.type,lhs,r2);
    else {
      if (!r1)
        ICBranchMemOp(out,CMemOp::Load,left.type,lhs,1); // RCX
      out.CompareRegisters(r1?r1:1,r2);
    }
  }
  const bool uns=cmp.cmp_unsigned || IsUnsigned(left.type) || IsUnsigned(right.type);
  out.LabelConditionBranch(branch,CmpCondition(cmp.code,uns)^(branch.code==IC_BR_ZERO),
                           code[branch.right].data);
  return true;
}

bool ICTestAndBranch(CCodeOut &out,const CIntermediateCode *code,
                     CIntermediateCode &branch,const CIntermediateCode &condition)
{
  CBranchMemory mem;
  // OptBrZero and OptBrNotZero pair a prefix decrement with ICFlagBranch.
  // The DEC or scaled pointer ADD supplies ZF. A separate TEST would
  // replace the other flags and loading the result would clobber RAX.
  if (condition.code==IC__MM && !condition.locked && condition.data &&
      IsInt(condition.type)) {
    const auto &target=code[condition.left];
    if (target.local_reg) {
      if (!ICDirectIncDec(code,condition))
        return false;
      ICRegIncDec(out,condition,target.local_reg,false,false);
    } else if (!ICAddSubEctImm(out,code,target,IC_SUB,condition.data))
      return false;
  } else if (const auto reg=ICLocalReg(condition))
    out.Test(reg);
  else if (condition.type==RT_F64 && condition.code==IC_DEREF && condition.local_reg)
    out.Test(condition.local_reg);
  else if (condition.type==RT_F64 && ICBranchMemory(out,code,condition,mem)) {
    // ICTestAndBranch tests the raw bits, including the sign of zero.
    ICBranchMemOp(out,CMemOp::Load,RT_F64,mem);
    out.Test();
  } else if (TypeSize(condition.type)==1 && ICBranchMemory(out,code,condition,mem,1)) {
    // TEST byte [mem],0xFF leaves RAX intact.
    ICBranchMemOp(out,CMemOp::TestBit,condition.type,mem,0,1);
    out.Bytes(UINT8_MAX);
  } else
    return false;
  out.LabelBranch(branch,branch.code,code[branch.right].data);
  return true;
}

bool EmitBitTestBranch(CCodeOut &out,const CIntermediateCode *code,
                        const CIntermediateCode &operand,unsigned bit,CIntermediateCode &branch)
{
  CBranchMemory mem;
  if (const auto reg=ICLocalReg(operand))
    out.Instruction(ICBitTestReg(operand.type,reg,bit));
  else if (ICBranchMemory(out,code,operand,mem,1)) {
    // OptPass5.HC tests MDF_IMM on a U16 CICType with a dword BT.
    const auto type=ICBitTestType(operand.type,bit);
    ICBranchMemOp(out,CMemOp::TestBit,type,mem,0,1);
    out.Bytes(bit<8?1U<<bit:bit);
  } else
    return false;
  out.LabelConditionBranch(branch,(bit<8?5:2)^(branch.code==IC_BR_ZERO),
                           code[branch.right].data);
  return true;
}

// Scalar unary instructions and the integer intrinsic family.
bool ICUnary(CCodeOut &out,CICode op,CRawType type)
{
  switch (op) {
    case IC_TOUPPER:
      out.Convert(type,RT_I64);
      out.Bytes(0x48,0x83,0xF8,'a',0x7C,10);
      out.Bytes(0x48,0x83,0xF8,'z',0x7F,4);
      out.Bytes(0x48,0x83,0xC0,0xE0);
      break;
    case IC_TO_BOOL:
      out.Convert(type,RT_I64);
      out.Test();
      out.SetBool(5);
      break;
    case IC_BSF: case IC_BSR:
      out.Convert(type,RT_I64);
      out.Bytes(0x48,0x0F,op==IC_BSF?0xBC:0xBD,0xC0);
      out.Bytes(0x75,3,0x48,0xF7,0xD0); // JNZ / NOT RAX
      break;
    case IC_ABS_I64:
      out.Convert(type,RT_I64);
      out.Test();
      out.Bytes(0x79,3,0x48,0xF7,0xD8); // JNS / NEG RAX
      break;
    case IC_SIGN_I64:
      out.Convert(type,RT_I64);
      ICCopyTemplate(out,CMP_TEMPLATE_SIGN_I64);
      break;
    case IC_SQR_I64: case IC_SQR_U64:
      out.Convert(type,RT_I64);
      if (op==IC_SQR_I64)
        out.Bytes(0x48,0x0F,0xAF,0xC0); // IMUL RAX,RAX
      else
        out.Bytes(0x48,0xF7,0xE0); // MUL RAX
      break;
    case IC_STRLEN:
      ICCopyTemplate(out,CMP_TEMPLATE_STRLEN);
      break;
    default:
      return false;
  }
  return true;
}

bool ICDirectIncDec(const CIntermediateCode *code,const CIntermediateCode &node)
{
  return IC__PP<=node.code && node.code<=IC_MM_ && !node.locked &&
         IsInt(node.type) && (node.data==1 ||
         (node.data>1 && node.data<=INT32_MAX && TypeSize(node.type)==8 &&
          code[node.left].local_reg));
}

void ICRegIncDec(CCodeOut &out,const CIntermediateCode &node,uint8_t reg,
                 bool read_old,bool read_new)
{
  const bool dec=node.code==IC__MM || node.code==IC_MM_;
  if (read_old) out.LocalLoad(reg);
  if (node.data==1)
    out.Bytes(0x48|(reg>=8?1:0),0xFF,0xC0|(dec?8:0)|(reg&7));
  else {
    // ICPreIncDec and ICPostIncDec use ICAddSubEctImm for scaled pointers.
    // A decrement is ADD with a negative immediate, including its flags.
    const COptRhs rhs{COptRhsKind::Imm32,dec?-int32_t(node.data):int32_t(node.data)};
    out.Instruction(ICBinaryRhs(IC_ADD,rhs,reg));
  }
  if (read_new) out.LocalLoad(reg);
}

void ICMinMax(CCodeOut &out,CICode op)
{
  uint8_t condition=op==IC_MIN_I64?0x4F:op==IC_MAX_I64?0x4C:
                    op==IC_MIN_U64?0x47:0x42;
  out.Bytes(0x59,0x48,0x39,0xC8); // POP RCX / CMP RAX,RCX
  out.Bytes(0x48,0x0F,condition,0xC1);
}

uint8_t ICBitEquGroup(CICode op,uint64_t value,uint8_t &bit)
{
  // ICAndEqu, ICOrEqu and ICXorEqu pass a single bit to ICBitOps.
  if (op == IC_AND)
    value = ~value;
  else if (op == IC_OR) {
    if (int64_t(value) <= INT8_MAX)
      return 0;
  } else if (op != IC_XOR)
    return 0;
  if (!ICSingleBit(value))
    return 0;
  bit=__builtin_ctzll(value);
  return op==IC_AND?6:op==IC_OR?5:7; // BTR, BTS, BTC
}

bool ICRegBitEqu(CCodeOut &out, CICode op, uint8_t reg, uint64_t value)
{
  uint8_t bit;
  const auto group=ICBitEquGroup(op,value,bit);
  if (!group)
    return false;
  // A 32-bit register write clears the upper half, including for BTR.
  if (bit >= 32 || reg >= 8)
    out.Bytes((bit >= 32 ? 0x48 : 0x40) | (reg >= 8));
  out.Bytes(0x0F, 0xBA, 0xC0 | (group<<3) | (reg & 7), bit);
  return true;
}

static void ICBitOps(CCodeOut &out,CICode op,const CBranchMemory &mem,uint8_t index,
                     bool immediate,int64_t bit,bool used)
{
  auto ins=ICBitMemory(op,mem.address,index,immediate,bit,false);
  if (!ins.count) {
    out.failed=true;
    return;
  }
  if (used)
    out.Bytes(0x31,0xC0); // XOR EAX,EAX
  if (mem.symbol) {
    // The immediate follows the disp32 and contributes to the RIP bias.
    if (immediate)
      --ins.count;
    if (!out.RipInstruction(ins,mem.symbol,mem.address.disp,immediate))
      out.failed=true;
    if (immediate)
      out.Bytes(bit);
  } else
    out.Instruction(ins);
  if (used)
    out.Bytes(0x0F,0x92,0xC0); // SETC AL
}

// OptPass6Lag gives the sum its own temporary. Line reads AL after a
// void callback, so the sum must not overwrite the preceding product.
static bool ICBitIndex(CCodeOut &out,const CIntermediateCode *code,
                       const CIntermediateCode &bit,unsigned depth,unsigned slots)
{
  if ((bit.code!=IC_ADD && bit.code!=IC_ADD_CONST) || !IsInt(bit.type) ||
      TypeSize(bit.type)!=8 || bit.chain || bit.cmp_link || bit.locked)
    return false;
  const auto &left=code[bit.left];
  if (!IsInt(left.type))
    return false;
  const bool constant=bit.code==IC_ADD_CONST;
  const auto reg=constant?16:ICLocalReg(code[bit.right]);
  if (constant && int64_t(bit.data)!=int32_t(bit.data))
    return false;
  if (!reg && (bit.rhs.kind!=COptRhsKind::Memory || bit.rhs.from_left))
    return false;
  CCodeOut::CSourceLine line(out,bit.line_num);
  const auto base=ICLocalReg(left);
  if (!base && !EmitValue(out,code,bit.left,depth+1,slots,left.type)) {
    out.failed=true;
    return true;
  }
  if (reg)
    out.Memory(CMemOp::Lea,RT_I64,base,reg,0,constant?int32_t(bit.data):0,2);
  else {
    out.LocalMove(2,base);
    out.Instruction(ICBinaryRhs(IC_ADD,bit.rhs,2));
  }
  return true;
}

bool EmitBitOp(CCodeOut &out,const CIntermediateCode *code,
               const CIntermediateCode &node,unsigned depth,unsigned slots,bool used)
{
  // PrsFunCall emits IC_CALL_START before the argument code. Even when
  // no registers need saving, its line points at the first argument.
  out.RecordSourceLine();
  const auto &ptr=code[node.left],&bit=code[node.right];
  const bool immediate=bit.code==IC_IMM_I64 && int64_t(bit.data)<64;
  auto index=ICLocalReg(bit);
  CBranchMemory number,mem,pointer;

  // OptPass4.HC folds the address of an lvalue into the bit instruction.
  // A pointer held in memory needs a separate load into RCX.
  CIntermediateCode target{};
  target.code=IC_DEREF;
  target.type=RT_I64;
  target.left=node.left;
  target.address=node.address;
  const bool direct=IsInt(ptr.type) && ICBranchMemory(out,code,target,mem,immediate);
  if (!direct && !(IsInt(ptr.type) && ICBranchMemory(out,code,ptr,pointer))) {
    // An address expression can overwrite the index. Keep a register
    // index in place only when the expression cannot change it.
    unsigned budget=128;
    const bool save=!immediate && (!index || !OptStableStoreValue(code,node.left,budget));
    if (save) {
      if (!index && !EmitValue(out,code,node.right,depth+1,slots,bit.type))
        return false;
      out.PushReg(index);
    }
    if (!EmitValue(out,code,node.left,depth+1,slots+save,ptr.type))
      return false;
    if (used)
      out.Bytes(0x48,0x89,0xC1); // MOV RCX,RAX
    if (save) {
      out.Bytes(0x5A); // POP RDX
      index=2;
    }
    mem={{uint8_t(used?1:0),16,0,0},nullptr};
    ICBitOps(out,node.code,mem,index,immediate,bit.data,used);
    return !out.failed;
  }

  // Compute the index before reading the pointer. A call can change it.
  if (!used && ICBitIndex(out,code,bit,depth+1,slots))
    index=2; // RDX is free until ICBitOps consumes the sum.
  const bool computed=!immediate && !index && bit.code!=IC_IMM_I64 &&
                      (!IsInt(bit.type) || !ICBranchMemory(out,code,bit,number));
  if (computed && !EmitValue(out,code,node.right,depth+1,slots,bit.type))
    return false;
  if (!direct) {
    ICBranchMemOp(out,CMemOp::Load,ptr.type,pointer,1);
    mem={{1,16,0,0},nullptr};
  }
  if (computed) {
    if (used) {
      out.Bytes(0x48,0x89,0xC2); // MOV RDX,RAX
      index=2;
    }
  } else if (!immediate && !index) {
    index=2; // RDX
    if (bit.code==IC_IMM_I64)
      out.MoveImmediate(index,bit.data);
    else
      ICBranchMemOp(out,CMemOp::Load,bit.type,number,index);
  }
  ICBitOps(out,node.code,mem,index,immediate,bit.data,used);
  return !out.failed;
}

// The pointer is evaluated after the divisor. A failed DIV must not store
// a quotient; the original unsigned dividend remains in memory on a fault.
void ICModU64(CCodeOut &out)
{
  out.Bytes(0x49,0x89,0xC0); // MOV R8,RAX
  out.Bytes(0x49,0x8B,0x00); // MOV RAX,[R8]
  out.Bytes(0x31,0xD2,0x48,0xF7,0xF1); // XOR EDX,EDX / DIV RCX
  out.Bytes(0x49,0x89,0x00,0x48,0x89,0xD0); // MOV [R8],RAX / MOV RAX,RDX
}

void ICSwap(CCodeOut &out,CICode op,uint8_t left,uint8_t right)
{
  constexpr CRawType types[]{RT_U8,RT_U16,RT_U32,RT_U64};
  const auto type=types[op-IC_SWAP_U8];
  if (left==right) {
    out.LocalMove(0,right);
    right=0;
  }
  // The expression path can already hold the right address in RCX.
  const uint8_t a=right==1?2:1,b=right==1?8:2;
  // Load both values before either store, including for overlapping fields.
  out.Memory(CMemOp::Load,type,left,16,0,0,a);
  out.Memory(CMemOp::Load,type,right,16,0,0,b);
  out.Memory(CMemOp::Store,type,right,16,0,0,a);
  out.Memory(CMemOp::Store,type,left,16,0,0,b);
}

void ICPort(CCodeOut &out,CICode op,bool immediate,uint8_t port)
{
  bool input=op<=IC_IN_U32;
  unsigned width=input?op-IC_IN_U8:op-IC_OUT_U8;
  if (input) {
    if (!immediate) out.Bytes(0x48,0x89,0xC2); // MOV RDX,RAX
    out.Bytes(0x31,0xC0); // Zero-extend every input width.
  }
  if (width==1) out.Bytes(0x66);
  uint8_t opcode=(input?0xE4:0xE6)+(width!=0)+(immediate?0:8);
  out.Bytes(opcode);
  if (immediate) out.Bytes(port);
}
