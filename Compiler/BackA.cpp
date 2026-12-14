#include "CompilerB.hpp"

static bool ICAddSubEctImm(CCodeOut &out, CICode op, uint8_t reg,
                           uint64_t value)
{
  if (op == IC_SUB) {
    value = 0 - value;
    op = IC_ADD;
  }
  if (value != uint64_t(int64_t(int32_t(value))))
    return false;
  if (!value && op != IC_AND) {
    // OptPass789A records the surviving operation even when ic_cnt is zero.
    out.RecordSourceLine();
    return true;
  }
  if (op == IC_ADD && (value == 1 || value == UINT64_MAX))
    out.Bytes(reg >= 8 ? 0x49 : 0x48, 0xFF,
              (value == 1 ? 0xC0 : 0xC8) | (reg & 7));
  else
    out.Instruction(
        ICBinaryRhs(op, {COptRhsKind::Imm32, int32_t(value), 0}, reg));
  return true;
}

bool EmitLocalAddSubConst(CCodeOut &out,const CIntermediateCode *code,
                          const CIntermediateCode &node,bool used,
                          unsigned depth,unsigned stack_slots)
{
  if (node.code!=IC_ASSIGN || node.locked)
    return false;
  const auto &target=code[node.left],&rhs=code[node.right];
  if (!target.local_reg || node.type!=target.type ||
      (target.type!=RT_I32 && target.type!=RT_U32) || !IsInt(rhs.type))
    return false;

  uint64_t amount;
  if (rhs.code==IC_ADD_CONST || rhs.code==IC_SUB_CONST)
    amount=rhs.data;
  else if ((rhs.code==IC_ADD || rhs.code==IC_SUB) &&
           code[rhs.right].code==IC_IMM_I64)
    amount=code[rhs.right].data;
  else
    return false;
  const auto delta=rhs.code==IC_SUB || rhs.code==IC_SUB_CONST?0-amount:amount;
  if (delta==uint64_t(int64_t(int32_t(delta))))
    return false;

  // ICAddSubEctImm uses a full-width register and the low immediate
  // dword when the assignment supplies a 32-bit destination type.
  CCodeOut::CSourceLine line(out,node.line_num);
  const auto reg=target.local_reg,src=code[rhs.left].local_reg;
  if (src) {
    if (src!=reg)
      out.LocalMove(reg,src);
  } else {
    if (!EmitValue(out,code,rhs.left,depth+1,stack_slots,code[rhs.left].type)) {
      out.failed=true;
      return true;
    }
    out.LocalStore(reg);
  }
  out.Bytes(reg>=8?0x49:0x48,0x81,0xC0|(reg&7));
  out.Immediate(delta,4);
  if (used)
    out.LocalLoad(reg);
  return true;
}

bool ICAddSubStore(CCodeOut &out, const CIntermediateCode *code,
                   const CIntermediateCode &rhs, CRawType type,
                   const CDirectAddress &dst)
{
  const auto width = TypeSize(type);
  if (rhs.left == NO_IC || rhs.locked)
    return false;
  uint64_t delta;
  if (rhs.code == IC_ADD_CONST || rhs.code == IC_SUB_CONST)
    delta = rhs.data;
  else if ((rhs.code == IC_ADD || rhs.code == IC_SUB) && rhs.right != NO_IC &&
           code[rhs.right].code == IC_IMM_I64)
    delta = code[rhs.right].data;
  else
    return false;
  const auto reg = ICLocalReg(code[rhs.left]);
  if (!reg || TypeSize(code[rhs.left].type) != 8)
    return false;
  if (rhs.code == IC_SUB || rhs.code == IC_SUB_CONST)
    delta = 0 - delta;
  // OptIC4 folds addition from a pointer-capable register into IC_LEA.
  // ICLea uses RCX for a folded memory destination. A plain pointer
  // dereference still receives the expression result in RAX.
  const bool indirect = dst.base != 5 && dst.index == 16 && !dst.disp;
  if (reg != 12 && reg != 13 && delta == uint64_t(int64_t(int32_t(delta))) &&
      (rhs.code == IC_ADD_CONST || indirect)) {
    const uint8_t tmp = indirect ? 0 : 1;
    out.Memory(CMemOp::Lea, RT_I64, reg, 16, 0, int32_t(delta), tmp);
    out.Memory(CMemOp::Store, type, dst.base, dst.index, dst.shift, dst.disp,
               tmp);
    return true;
  }
  if (width >= 8 || indirect)
    return false;
  // ICAddSubEctImm copies the register at the result width before the update.
  out.Memory(CMemOp::Store, type, dst.base, dst.index, dst.shift, dst.disp,
             reg);
  if (delta == 1 || delta == UINT64_MAX)
    out.Memory(CMemOp::IncDec, type, dst.base, dst.index, dst.shift, dst.disp,
               delta != 1);
  else if (delta) {
    const bool short_imm =
        width == 1 || delta == uint64_t(int64_t(int8_t(delta)));
    out.Memory(short_imm ? CMemOp::UpdateImm8 : CMemOp::UpdateImmFull, type, dst.base,
               dst.index, dst.shift, dst.disp);
    out.Immediate(delta, short_imm ? 1 : width);
  }
  return true;
}

bool ICRegArithmetic(CCodeOut &out, const CIntermediateCode *code,
                     const CIntermediateCode &rhs, uint8_t reg)
{
  const auto op = rhs.code;
  if (TypeSize(rhs.type) != 8 || rhs.locked || rhs.left == NO_IC ||
      (!ICIsAddEct(op) && op != IC_SHL_CONST && op != IC_SHR_CONST))
    return false;
  const auto left = ICLocalReg(code[rhs.left]);
  if (!left || TypeSize(code[rhs.left].type) != 8)
    return false;
  if (op == IC_SHL_CONST || op == IC_SHR_CONST) {
    if (left != reg)
      out.LocalMove(reg, left);
    const auto group = op == IC_SHL_CONST     ? 0xE0
                       : IsUnsigned(rhs.type) ? 0xE8
                                              : 0xF8;
    out.Bytes(reg >= 8 ? 0x49 : 0x48, rhs.data == 1 ? 0xD1 : 0xC1,
              group | (reg & 7));
    if (rhs.data != 1)
      out.Bytes(rhs.data);
    return true;
  }
  if (rhs.right == NO_IC || !IsInt(code[rhs.right].type))
    return false;
  const auto &right = code[rhs.right];
  if (right.code == IC_IMM_I64) {
    if (reg == left)
      return ICAddSubEctImm(out, op, reg, right.data);
    if (op == IC_ADD)
      return false;
    out.MoveImmediate(reg, right.data);
    out.Instruction(ICBinaryRhs(op, {COptRhsKind::Reg, 0, left}, reg));
    return true;
  }
  auto src = ICLocalReg(right);
  if (!src || TypeSize(right.type) != 8)
    return false;
  if (reg == src && reg != left)
    src = left;
  else if (reg != left)
    out.LocalMove(reg, left);
  out.Instruction(ICBinaryRhs(op, {COptRhsKind::Reg, 0, src}, reg));
  return true;
}

uint8_t CmpCondition(CICode op, bool uns)
{
  switch (op) {
  case IC_EQU_EQU:
    return 4; // E
  case IC_NOT_EQU:
    return 5; // NE
  case IC_LESS:
    return uns ? 2 : 12;
  case IC_GREATER_EQU:
    return uns ? 3 : 13;
  case IC_GREATER:
    return uns ? 7 : 15;
  default:
    return uns ? 6 : 14; // BE or LE
  }
}

static void IntDiv(CCodeOut &out,bool uns)
{
  if (uns)
    out.Bytes(0x31,0xD2,0x48,0xF7,0xF1); // XOR EDX,EDX / DIV RCX
  else
    out.Bytes(0x48,0x99,0x48,0xF7,0xF9); // CQO / IDIV RCX
}

static void IntShift(CCodeOut &out,CICode op,bool uns,uint8_t reg)
{
  const uint8_t group=op==IC_SHL?0xE0:uns?0xE8:0xF8;
  out.Bytes(reg>=8?0x49:0x48,0xD3,group+(reg&7)); // SHL/SHR/SAR reg,CL
}

bool ICLoadAsmAddr(CCodeOut &out,const CIntermediateCode &node,uint8_t reg)
{
  if (node.code==IC_ABS_ADDR) {
    out.MoveRAX(node.data);
    if (reg)
      out.LocalMove(reg,0);
  } else {
    out.MoveImmediate(1,node.data);
    out.Memory(CMemOp::Load,RT_I64,1,16,0,0,reg);
  }
  return true;
}

void ICBinaryAsmAddr(CCodeOut &out,CICode op,const CIntermediateCode &left,
                     const CIntermediateCode &right)
{
  // The reference keeps the first assembler address in the virtual stack register.
  ICLoadAsmAddr(out,left,9);
  ICLoadAsmAddr(out,right,0);
  ICAsmDistanceResult(out,op,true);
}

bool ICAsmDistanceResult(CCodeOut &out,CICode op,bool use_r9)
{
  if (op!=IC_ADD && op!=IC_SUB)
    return false;
  if (use_r9) {
    if (op==IC_SUB)
      out.Bytes(0x48,0xF7,0xD8); // NEG RAX
    out.Bytes(0x49,0x03,0xC1); // ADD RAX,R9
    out.r9_live=false;
  } else {
    out.Bytes(0x59); // POP RCX
    if (op==IC_ADD)
      out.Bytes(0x48,0x03,0xC1); // ADD RAX,RCX
    else {
      out.Bytes(0x48,0x2B,0xC8); // SUB RCX,RAX
      out.LocalMove(0,1);
    }
  }
  return true;
}

void ICBinaryOperands(CCodeOut &out,bool use_r9)
{
  out.LocalMove(1,0);
  if (use_r9) {
    out.LocalMove(0,9);
    out.r9_live=false;
  } else
    out.Bytes(0x58); // POP RAX
}

void IntBinary(CCodeOut &out, CICode op, bool uns)
{
  switch (op) {
  case IC_ADD:
    out.Bytes(0x48, 0x01, 0xC8);
    break; // ADD RAX,RCX
  case IC_SUB:
    out.Bytes(0x48, 0x29, 0xC8);
    break;
  case IC_MUL:
    out.Bytes(0x48, 0x0F, 0xAF, 0xC1);
    break;
  case IC_AND:
  case IC_AND_AND:
    out.Bytes(0x48, 0x21, 0xC8);
    break;
  case IC_OR:
  case IC_OR_OR:
    out.Bytes(0x48, 0x09, 0xC8);
    break;
  case IC_XOR:
  case IC_XOR_XOR:
    out.Bytes(0x48, 0x31, 0xC8);
    break;
  case IC_SHL:
  case IC_SHR:
    IntShift(out,op,uns,0);
    break;
  case IC_DIV:
  case IC_MOD:
    IntDiv(out,uns);
    if (op == IC_MOD)
      out.Bytes(0x48, 0x89, 0xD0);
    break;
  default:
    out.Bytes(0x48, 0x39, 0xC8); // CMP RAX,RCX
    out.SetBool(CmpCondition(op, uns));
    break;
  }
}

bool ICDirectLeft(CCodeOut &out,const CIntermediateCode *code,
                  const CIntermediateCode &node,const void *symbol,CIntermediateCode *branch)
{
  const auto &left=code[node.left];
  const auto &arg=node.rhs;
  const auto reg=arg.kind==COptRhsKind::Reg?arg.reg:0;
  const auto op=node.code;
  const bool qword=reg || TypeSize(left.type)==8;
  const CBranchMemory mem{{arg.reg,arg.index,arg.shift,arg.disp},symbol};
  auto load=[&](uint8_t dst) {
    if (reg)
      out.LocalMove(dst,reg);
    else
      ICBranchMemOp(out,CMemOp::Load,left.type,mem,dst);
  };
  if (branch) {
    if (reg)
      out.CompareRegisters(reg,0);
    else if (qword)
      ICBranchMemOp(out,CMemOp::CmpMemReg,left.type,mem);
    else {
      load(1);
      out.CompareRegisters(1,0);
    }
    const bool uns=node.cmp_unsigned || IsUnsigned(left.type) || IsUnsigned(code[node.right].type);
    out.LabelConditionBranch(*branch,CmpCondition(op,uns)^(branch->code==IC_BR_ZERO),
                             code[branch->right].data);
  } else if (qword && (ICIsAddEct(op) || op==IC_SUB)) {
    // ICSub negates arg2 in RAX, then adds the folded arg1.
    if (op==IC_SUB)
      out.Bytes(0x48,0xF7,0xD8); // NEG RAX
    const auto ins=ICBinaryRhs(op==IC_SUB?IC_ADD:op,arg);
    if (symbol)
      return out.RipInstruction(ins,symbol,arg.disp);
    out.Instruction(ins);
  } else if (op==IC_MUL) {
    if (!reg)
      load(1);
    out.Bytes(reg>=8?0x49:0x48,0xF7,
              (IsUnsigned(node.type)?0xE0:0xE8)|(reg?reg&7:1));
  } else {
    out.LocalMove(1,0); // MOV RCX,RAX
    load(0);
    const bool uns=ICIsComparison(op)?
        node.cmp_unsigned || IsUnsigned(left.type) || IsUnsigned(code[node.right].type):
        IsUnsigned(node.type);
    IntBinary(out,op,uns);
  }
  return !out.failed;
}

bool ICAddSubEctImm(CCodeOut &out,const CIntermediateCode *code,
                    const CIntermediateCode &target,CICode op,uint64_t value)
{
  CBranchMemory dst;
  uint8_t bit;
  if (const auto group=ICBitEquGroup(op,value,bit)) {
    if (!ICBranchMemory(out,code,target,dst,1))
      return false;
    // BackB.HC::ICBitOps uses a dword for indices below 32.
    ICBranchMemOp(out,CMemOp::UpdateBit,bit<32?RT_U32:RT_U64,dst,group,1);
    out.Immediate(bit,1);
    return true;
  }
  if (op==IC_SUB) {
    op=IC_ADD;
    value=0-value;
  }
  const auto type=target.type;
  const auto width=TypeSize(type);
  if (width==8 && value!=uint64_t(int64_t(int32_t(value))))
    return false;
  const bool unit=op==IC_ADD && (value==1 || value==UINT64_MAX);
  const bool small=width==1 || value==uint64_t(int64_t(int8_t(value)));
  const unsigned suffix=unit?0:small?1:width==2?2:4;
  if (!ICBranchMemory(out,code,target,dst,suffix))
    return false;
  if (unit)
    ICBranchMemOp(out,CMemOp::IncDec,type,dst,value!=1);
  else if (value || op==IC_AND) {
    const auto group=op==IC_ADD?0:op==IC_OR?1:op==IC_AND?4:6;
    ICBranchMemOp(out,small?CMemOp::UpdateImm8:CMemOp::UpdateImmFull,
                  type,dst,group,suffix);
    out.Immediate(value,suffix);
  } else
    out.RecordSourceLine();
  return true;
}

bool ICAddSubEctEqu(CCodeOut &out, const CIntermediateCode *code,
                    const CIntermediateCode &node, unsigned stack_slots)
{
  if (node.code < IC_AND_EQU || node.code > IC_SUB_EQU || node.locked)
    return false;
  const auto &target = code[node.left], &rhs = code[node.right];
  if (node.type!=target.type || !IsInt(target.type) || !IsInt(rhs.type))
    return false;
  const auto reg = ICLocalReg(rhs), dst = ICLocalReg(target);
  const auto op = ICCompoundOp(node.code);
  if (!dst && rhs.code==IC_IMM_I64) {
    CCodeOut::CSourceLine line(out,node.line_num);
    return ICAddSubEctImm(out,code,target,op,rhs.data);
  }
  if (TypeSize(target.type)!=8 || TypeSize(rhs.type)!=8)
    return false;
  CDirectAddress direct;
  if (!dst) {
    if (!reg || !DirectAddress(code, target, direct))
      return false;
    CCodeOut::CSourceLine line(out, node.line_num);
    out.Memory(CMemOp::Update, target.type, direct.base, direct.index,
               direct.shift, direct.disp, op, reg);
    return true;
  }
  CCodeOut::CSourceLine line(out, node.line_num);
  if (rhs.code == IC_IMM_I64)
    return ICRegBitEqu(out, op, dst, rhs.data) ||
           ICAddSubEctImm(out, op, dst, rhs.data);
  if (!reg) {
    if (rhs.code != IC_CALL && rhs.code != IC_CALL_INDIRECT &&
        !ICIsAddEct(rhs.code) && rhs.code != IC_SUB &&
        rhs.code != IC_SHL_CONST && rhs.code != IC_SHR_CONST)
      return false;
    if (!EmitValue(out, code, node.right, 1, stack_slots, rhs.type)) {
      out.failed = true;
      return true;
    }
  }
  out.Instruction(ICUpdateReg(op, dst, reg));
  return true;
}

bool ICRaxCompound(CCodeOut &out,CICode code,CRawType type,
                    const void *rip_symbol,int32_t disp,bool used,uint8_t local_reg)
{
  const auto memory=[&](CMemOp mode,uint8_t group=0) {
    if (local_reg) {
      if (mode==CMemOp::Load)
        out.LocalMove(group,local_reg);
      else
        out.LocalMove(local_reg,group);
    } else if (rip_symbol)
      return out.RipMemory(mode,type,rip_symbol,disp,group);
    else
      out.Memory(mode,type,5,16,0,disp,group);
    return !out.failed;
  };
  const auto op=ICCompoundOp(code);
  uint8_t result=0;
  if (op==IC_MUL) {
    // ICMulEqu multiplies the incoming RAX by the value loaded in RBX.
    if (!memory(CMemOp::Load,3))
      return false;
    out.Bytes(0x48,0xF7,IsUnsigned(type)?0xE3:0xEB); // MUL/IMUL RBX
  } else if (code<=IC_MOD_EQU) {
    out.LocalMove(1,0); // MOV RCX,RAX
    if (op==IC_DIV || op==IC_MOD) {
      if (!memory(CMemOp::Load))
        return false;
      IntDiv(out,IsUnsigned(type));
      // ICDivEqu stores the remainder from RDX, leaving the quotient in RAX.
      result=op==IC_MOD?2:0;
    } else {
      result=local_reg;
      if (!local_reg && !memory(CMemOp::Load))
        return false;
      IntShift(out,op,IsUnsigned(type),result);
    }
  } else {
    // ICAddSubEctEqu can update an unused qword in place.
    if (!local_reg && !used && TypeSize(type)==8)
      return memory(CMemOp::Update,op);
    result=local_reg?local_reg:1;
    if (!local_reg && !memory(CMemOp::Load,result))
      return false;
    if (local_reg && !used && TypeSize(type)==8)
      out.Instruction(ICUpdateReg(op,result,0));
    else
      out.Instruction(ICBinaryRhs(op,{COptRhsKind::Reg,0,0},result));
  }
  if ((!local_reg || result!=local_reg) && !memory(CMemOp::Store,result))
    return false;
  if (used && result)
    out.LocalMove(0,result);
  return !out.failed;
}

bool ICLockedUpdate(CCodeOut &out, CICode op, CRawType type, bool postfix)
{
  // RDX holds the lvalue address and RAX holds the right operand.
  size_t width = TypeSize(type);
  if (!width || type == RT_F64)
    return false;
  if (op == IC_ADD_EQU || op == IC_SUB_EQU) {
    if (op == IC_SUB_EQU)
      out.Bytes(0x48, 0xF7, 0xD8); // NEG RAX
    if (!postfix)
      out.Bytes(0x48, 0x89, 0xC1); // MOV RCX,RAX
    out.Bytes(0xF0); // LOCK
    if (width == 2) out.Bytes(0x66);
    if (width == 8) out.Bytes(0x48);
    out.Bytes(0x0F, width == 1 ? 0xC0 : 0xC1, 0x02); // XADD [RDX],RAX
    if (!postfix)
      out.Bytes(0x48, 0x01, 0xC8); // ADD RAX,RCX
  } else if (IC_AND_EQU <= op && op <= IC_XOR_EQU) {
    // Keep both the right operand and the successful new value.
    constexpr uint8_t ins[]{0x21, 0x09, 0x31};
    out.Bytes(0x48, 0x89, 0xC1); // MOV RCX,RAX
    out.Bytes(0x48, 0x89, 0xD0); // MOV RAX,RDX
    out.Load(type);
    auto retry = out.size;
    out.Bytes(0x49, 0x89, 0xC0); // MOV R8,RAX
    out.Bytes(0x49, ins[op - IC_AND_EQU], 0xC8);
    out.Bytes(0xF0); // LOCK
    if (width == 2) out.Bytes(0x66);
    out.Bytes(width == 8 ? 0x4C : 0x44, 0x0F,
              width == 1 ? 0xB0 : 0xB1, 0x02); // CMPXCHG [RDX],R8
    out.PatchBranch(out.Branch(IC_BR_NOT_ZERO, true), retry, true);
    out.Bytes(0x4C, 0x89, 0xC0); // MOV RAX,R8
  } else
    return false;
  out.Extend(type, 0xC0);
  return !out.failed;
}

void ICCompoundAssign(CCodeOut &out, CIntermediateCode node,
                      const CIntermediateCode &rhs, CRawType left,
                      CRawType right, bool by_val, unsigned stack_slots,
                      uint8_t local_reg, const COptAddress *frame)
{
  auto op=ICCompoundOp(node.code);
  bool bit_op = ICIsBitwiseAssign(node.code);
  if (bit_op) {
    out.Convert(right, RT_I64);
  } else if (IsInt(left) && IsInt(right) && rhs.code == IC_IMM_I64 &&
             rhs.data && !(rhs.data & (rhs.data - 1))) {
    // OptPass012 replaces powers of two in *=, /= and %=.
    switch (op) {
    case IC_MUL:
    case IC_DIV:
      out.MoveRAX(__builtin_ctzll(rhs.data));
      op = op == IC_MUL ? IC_SHL : IC_SHR;
      break;
    case IC_MOD:
      out.MoveRAX(rhs.data - 1);
      op = IC_AND;
      break;
    default:
      break;
    }
  }
  out.Bytes(0x48, 0x89, 0xC1);       // MOV RCX,RAX
  if (local_reg)
    out.LocalLoad(local_reg);
  else if (frame)
    out.Memory(CMemOp::Load,left,5,16,0,frame->disp);
  else {
    out.Bytes(0x48, 0x8B, 0x04, 0x24); // MOV RAX,[RSP]
    out.Load(left);
  }
  if (by_val && IsInt(left) && IsInt(right) && rhs.code==IC_IMM_I64 &&
      (op==IC_ADD || op==IC_SUB)) {
    // ICAddSubEctImm uses INC/DEC for unit steps, preserving carry.
    auto delta=op==IC_ADD?rhs.data:0-rhs.data;
    if (!delta) return;
    if (delta==1 || delta==UINT64_MAX) {
      auto width=local_reg?8:TypeSize(left);
      if (width==2) out.Bytes(0x66);
      if (width==8) out.Bytes(0x48);
      out.Bytes(width==1?0xFE:0xFF,delta==1?0xC0:0xC8);
      out.Extend(left,0xC0);
      return;
    }
  }
  if (!bit_op && (left == RT_F64 || right == RT_F64)) {
    node.code = op;
    FltBinary(out, node, left, right, stack_slots);
    out.Convert(RT_F64, left);
    out.Extend(left, 0xC0);
  } else {
    IntBinary(out, op, IsUnsigned(left));
    if (by_val && rhs.code == IC_IMM_I64 && (op == IC_ADD || op == IC_SUB))
      out.Extend(left, 0xC0);
  }
}
