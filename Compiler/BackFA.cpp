#include "CompilerB.hpp"

uint8_t FltArithGroup(CICode op,bool reverse)
{
  switch (op) {
    case IC_ADD: return 0;
    case IC_MUL: return 1;
    case IC_SUB: return reverse ? 5 : 4;
    default:     return reverse ? 7 : 6; // FDIVR or FDIV
  }
}

bool FltConst(const CIntermediateCode &node, uint64_t &bits)
{
  if (node.code == IC_IMM_F64)
    bits = node.data;
  else if (node.code == IC_IMM_I64 && IsInt(node.type))
    bits = F64FromI64(node.data); // OptPass3.HC promotes integer literals.
  else
    return false;
  return true;
}

void FltLoadConst(CCodeOut &out, uint64_t bits)
{
  if (auto op = ICBuiltInFloatConst(bits, GetOptionCpp(OPTf_NO_BUILTIN_CONST)))
    out.Bytes(op & 255, op >> 8);
  else
    out.FloatConstant(0xDD, 0, bits); // FLD
}

bool ICFPush(CCodeOut &out, const CIntermediateCode *code,
             const CIntermediateCode &node)
{
  CBranchMemory mem;
  if (!node.local_reg && !ICBranchMemory(out,code,node,mem))
    return false;
  CCodeOut::CSourceLine line(out, node.line_num);
  if (node.local_reg)
    out.PushReg(node.local_reg);
  else
    ICBranchMemOp(out, CMemOp::Push, RT_F64, mem);
  out.FloatMem(0xDD, 0, 0); // FLD qword [RSP]
  out.FloatMem(0xDD, 1, 0); // FISTTP qword [RSP]
  out.Bytes(0x58, 0x50);    // The conversion also leaves the argument in RAX.
  return true;
}

struct CFloatOperand
{
  CBranchMemory mem{};
  uint64_t bits=0;
  uint8_t reg=0;
  bool imm=false;
};

static bool ICFStoreOperand(CCodeOut &out,const CIntermediateCode *code,
                            const CIntermediateCode &node,CFloatOperand &arg)
{
  if (FltConst(node,arg.bits)) {
    arg.imm=true;
    return true;
  }
  if (node.type!=RT_F64 || node.code!=IC_DEREF || node.locked)
    return false;
  if ((arg.reg=node.local_reg))
    return true;
  if (!ICBranchMemory(out,code,node,arg.mem))
    return false;
  // OptIC4 cannot fold a displacement into a non-pointer variable.
  const auto &addr=arg.mem.address;
  return (addr.base!=12 && addr.base!=13) || (!addr.disp && addr.index==16);
}

static void ICFModArg(CCodeOut &out,const CFloatOperand &arg,uint8_t reg)
{
  if (arg.imm)
    out.MoveImmediate(reg,arg.bits);
  else if (arg.reg)
    out.LocalMove(reg,arg.reg);
  else
    ICBranchMemOp(out,CMemOp::Load,RT_F64,arg.mem,reg);
}

bool ICFOpStore(CCodeOut &out,const CIntermediateCode *code,
                const CIntermediateCode &node)
{
  if (node.code!=IC_ASSIGN || node.type!=RT_F64 || node.locked)
    return false;
  const auto &op=code[ICF64Value(code,node.right)];
  if (op.type!=RT_F64 || op.locked)
    return false;
  CFloatOperand dst,lhs,rhs;
  auto arithmetic=op.code;
  switch (op.code) {
    case IC_ADD: case IC_SUB: case IC_MUL: case IC_DIV: case IC_MOD:
      if (!ICFStoreOperand(out,code,code[ICF64Value(code,op.right)],rhs))
        return false;
      break;
    case IC_ADD_CONST: case IC_SUB_CONST: case IC_F64_SUBR_CONST: case IC_F64_MUL_CONST:
      arithmetic=op.code==IC_ADD_CONST?IC_ADD:op.code==IC_F64_MUL_CONST?IC_MUL:IC_SUB;
      rhs.imm=true;
      rhs.bits=op.data;
      break;
    default:
      return false;
  }
  if (!ICFStoreOperand(out,code,code[node.left],dst) || dst.imm ||
      !ICFStoreOperand(out,code,code[ICF64Value(code,op.left)],lhs) ||
      (lhs.imm && rhs.imm))
    return false;

  // OptPass6 gives an unused assignment's destination to the arithmetic
  // instruction. Only that instruction remains in the debugger map.
  CCodeOut::CSourceLine line(out,op.line_num);
  if (op.code==IC_MOD) {
    // ICFMod uses the FPREM template and leaves the remainder in RAX.
    ICFModArg(out,rhs,0);
    ICFModArg(out,lhs,2);
    ICCopyTemplate(out,CMP_TEMPLATE_MOD);
    if (dst.reg)
      out.LocalStore(dst.reg);
    else
      ICBranchMemOp(out,CMemOp::Store,RT_F64,dst.mem);
    return true;
  }

  // ICFOp pushes the right operand first. Reuse the oldest slot for
  // the rounded result and pop it directly into the destination.
  if (rhs.reg)
    out.PushReg(rhs.reg);
  if (lhs.reg)
    out.PushReg(lhs.reg);
  if (!lhs.reg && !rhs.reg)
    out.StackAdjust(-8);
  // ICFOp loads a built-in constant first, including on the right.
  // The other literals stay in the RIP-relative constant pool.
  const bool swap=rhs.imm && ICBuiltInFloatConst(rhs.bits,GetOptionCpp(OPTf_NO_BUILTIN_CONST));
  const auto &first=swap?rhs:lhs,&second=swap?lhs:rhs;
  if (first.imm)
    FltLoadConst(out,first.bits);
  else if (first.reg)
    out.FloatMem(0xDD,0,0);
  else
    ICBranchMemOp(out,CMemOp::FltLoad,RT_F64,first.mem);
  const auto group=FltArithGroup(arithmetic,swap!=(op.code==IC_F64_SUBR_CONST));
  if (second.imm)
    out.FloatConstant(0xDC,group,second.bits);
  else if (second.reg)
    out.FloatMem(0xDC,group,first.reg!=0);
  else
    ICBranchMemOp(out,CMemOp::FltArith,RT_F64,second.mem,group);
  const bool pair=lhs.reg && rhs.reg;
  out.FloatMem(0xDD,3,pair);
  if (pair)
    out.StackAdjust(8);
  if (dst.reg) {
    if (dst.reg>=8)
      out.Bytes(0x49);
    out.Bytes(0x58+(dst.reg&7));
  } else
    ICBranchMemOp(out,CMemOp::Pop,RT_F64,dst.mem);
  return true;
}

static void FltCompareStack(CCodeOut &out,bool reverse)
{
  out.FloatMem(0xDD,0,reverse?1:0);
  out.FloatMem(0xDD,0,reverse?0:1);
  out.Bytes(0xDF,0xF1,0xDD,0xC0,0xD9,0xF7); // FCOMIP / FFREE / FINCSTP
  out.DropPair();
}

uint8_t FltBranchCondition(CICode op)
{
  // ICFCmpAndBranch compares the right operand against the left.
  switch (op) {
  case IC_LESS:
    return 7; // JA
  case IC_GREATER_EQU:
    return 6; // JBE
  case IC_GREATER:
    return 2; // JB
  default:
    return 3; // JAE for <=
  }
}

uint8_t FltBranchCompare(CCodeOut &out, CICode op, CRawType left,
                         CRawType right)
{
  out.Bytes(0x50, 0x51); // PUSH RAX / PUSH RCX
  out.ToFloat(left, 1);
  out.ToFloat(right, 0);
  FltCompareStack(out, true);
  return FltBranchCondition(op);
}

void FltEqualityFlags(CCodeOut &out,CRawType left,CRawType right)
{
  out.Bytes(0x50,0x51); // PUSH RAX / PUSH RCX
  out.ToFloat(left,1);
  out.ToFloat(right,0);
  out.Bytes(0x5A,0x58); // POP RDX / POP RAX
  out.CompareRegisters(0,2);
}

void FltBranchCompareX87(CCodeOut &out,CRawType left,bool keep_right)
{
  // The right result is still in ST0, above the saved left operand.
  out.ToFloat(left,0);
  out.FloatMem(0xDD,0,0);
  out.Bytes(0xDF,0xF1); // FCOMIP ST0,ST1
  if (keep_right)
    out.FloatMem(0xDD,3,0); // FSTP
  else
    out.Bytes(0xDD,0xC0,0xD9,0xF7); // FFREE / FINCSTP
  out.Bytes(0x58); // POP RAX
}

void FltBinary(CCodeOut &out, const CIntermediateCode &node,
               CRawType left,CRawType right,unsigned stack_slots)
{
  auto op = node.code;
  if (op==IC_AND || op==IC_OR || op==IC_XOR || op==IC_SHL || op==IC_SHR) {
    // The reference applies these operations to the binary64 words.
    if (left!=RT_F64)
      out.Convert(left, RT_F64);
    else if (right!=RT_F64) {
      out.Bytes(0x51); // PUSH RCX
      out.ToFloat(right, 0);
      out.Bytes(0x59); // POP RCX
    }
    IntBinary(out, op, false);
    return;
  }
  out.Bytes(0x50, 0x51); // PUSH RAX / PUSH RCX
  out.ToFloat(left, 1);
  out.ToFloat(right, 0);
  if (op == IC_POWER) {
    // SYS_POW takes its binary64 operands in RDX and RAX.
    const bool aot=out.AOT();
    if (!aot) {
      auto address=CmpSysExport("SYS_POW");
      if (!address) {
        out.failed=true;
        return;
      }
      out.MoveRAX(address);
      out.Bytes(0x48,0x89,0xC1); // MOV RCX,RAX
    }
    out.Bytes(0x58,0x5A); // POP RAX / POP RDX
    bool spilled=out.SpillR9();
    bool pad = !((stack_slots+spilled) & 1);
    if (pad)
      out.Bytes(0x48, 0x83, 0xEC, 8); // SUB RSP,8
    if (aot)
      out.AOTPowCall();
    else
      out.Bytes(0xFF,0xD1); // CALL RCX
    if (pad)
      out.Bytes(0x48, 0x83, 0xC4, 8); // ADD RSP,8
    out.RestoreR9(spilled);
    return;
  }
  // OptPass789A.HC uses ICCmp for both equality operators, including F64.
  if (op==IC_EQU_EQU || op==IC_NOT_EQU) {
    out.Bytes(0x48, 0x8B, 0x44, 0x24, 8); // MOV RAX,[RSP+8]
    out.Bytes(0x48, 0x3B, 0x04, 0x24); // CMP RAX,[RSP]
    out.SetBool(CmpCondition(op, true));
    out.DropPair();
    return;
  }
  if (ICIsComparison(op)) {
    if ((node.chain || node.cmp_link) && op>=IC_LESS) {
      const bool reverse=op==IC_GREATER || op==IC_LESS_EQU;
      FltCompareStack(out,reverse);
      out.SetBool(op==IC_LESS || op==IC_GREATER?2:3);
      return;
    }
    out.FloatMem(0xDD, 0, 0);
    out.FloatMem(0xDD, 0, 1);
    out.Bytes(0xDF, 0xE9, 0xDD, 0xD8); // FUCOMIP ST0,ST1 / FSTP ST0
    out.DropPair();
    out.SetBool(CmpCondition(op, true));
    if (op == IC_LESS || op == IC_LESS_EQU)
      out.Bytes(0x0F, 0x9B, 0xC2, 0x20, 0xD0); // SETNP DL / AND AL,DL
    return;
  }
  if (op == IC_MOD) {
    out.Bytes(0x58,0x5A); // POP RAX / POP RDX
    ICCopyTemplate(out,CMP_TEMPLATE_MOD);
    return;
  } else {
    out.FloatMem(0xDD, 0, 1);
    out.FloatMem(0xDC,FltArithGroup(op,false),0);
  }
  out.FloatMem(0xDD,3,1);
  out.Bytes(0x59,0x58); // POP RCX / POP RAX
}
