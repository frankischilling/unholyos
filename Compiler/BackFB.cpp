#include "CompilerB.hpp"

extern "C" const uint32_t CMP_TEMPLATES[], CMP_TEMPLATES_DONT_PUSH_POP[];

bool ICFCmpAndBranch(CCodeOut &out, const CIntermediateCode *code,
                     CIntermediateCode &branch, const CIntermediateCode &cmp)
{
  const auto &left = code[ICF64Value(code, cmp.left)];
  const auto &right = code[ICF64Value(code, cmp.right)];
  CBranchMemory lhs, rhs;
  uint64_t a, b;
  const bool imm1 = FltConst(left, a), imm2 = FltConst(right, b);
  // Check both addresses before emitting either load. A computed address
  // can call a function and must go through the expression path.
  if ((!imm1 && (left.type!=RT_F64 ||
                 (!left.local_reg && !ICBranchMemory(out,code,left,lhs)))) ||
      (!imm2 && (right.type!=RT_F64 ||
                 (!right.local_reg && !ICBranchMemory(out,code,right,rhs)))))
    return false;
  // OptBrZero and OptBrNotZero keep the branch's line when they free
  // the comparison. BackFB.HC pushes the right register first.
  if (right.local_reg)
    out.PushReg(right.local_reg);
  if (left.local_reg)
    out.PushReg(left.local_reg);
  if (imm1)
    FltLoadConst(out, a);
  else if (left.local_reg)
    out.FloatMem(0xDD,0,0);
  else
    ICBranchMemOp(out, CMemOp::FltLoad, RT_F64, lhs);
  if (imm2)
    FltLoadConst(out, b);
  else if (right.local_reg)
    out.FloatMem(0xDD,0,left.local_reg!=0);
  else
    ICBranchMemOp(out, CMemOp::FltLoad, RT_F64, rhs);
  out.Bytes(0xDF, 0xF1, 0xDD, 0xC0, 0xD9, 0xF7); // FCOMIP / FFREE / FINCSTP
  // POP RBX discards each slot without touching the flags or RAX.
  if (left.local_reg)
    out.Bytes(0x5B);
  if (right.local_reg)
    out.Bytes(0x5B);
  const auto cc = FltBranchCondition(cmp.code) ^ (branch.code == IC_BR_ZERO);
  out.LabelConditionBranch(branch, cc, code[branch.right].data);
  return true;
}

void ICFOpEqu(CCodeOut &out,CICode op,uint8_t base,int32_t disp,bool stack_result)
{
  // ST0 already holds the right operand. FSUBR and FDIVR keep the
  // destination as the left operand.
  out.Memory(CMemOp::FltArith,RT_F64,base,16,0,disp,FltArithGroup(op,true));
  if (stack_result) {
    out.Bytes(0x50);
    out.FloatMem(0xDD,3,0);
    out.Bytes(0x58);
  } else
    out.Memory(CMemOp::FltStore,RT_F64,base,16,0,disp);
}

bool ICFIncDec(CCodeOut &out, const CIntermediateCode *code,
               const CIntermediateCode &node, bool used)
{
  if (node.code < IC__PP || node.code > IC_MM_ || node.locked || !node.data ||
      node.type != RT_F64)
    return false;
  const auto &target = code[node.left];
  CBranchMemory mem;
  if (target.type!=RT_F64 || (!target.local_reg && !ICBranchMemory(out,code,target,mem)))
    return false;
  CCodeOut::CSourceLine line(out, node.line_num);
  const bool save_old = used && (node.code == IC_PP_ || node.code == IC_MM_);
  const bool inc = node.code == IC_PP_ || node.code == IC__PP;
  if (target.local_reg)
    out.LocalLoad(target.local_reg);
  else
    ICBranchMemOp(out, CMemOp::Load, RT_F64, mem);
  if (save_old)
    out.Bytes(0x48, 0x8B, 0xD0); // MOV RDX,RAX
  ICCopyTemplate(out, inc ? CMP_TEMPLATE_INC : CMP_TEMPLATE_DEC);
  if (target.local_reg)
    out.LocalStore(target.local_reg);
  else
    ICBranchMemOp(out, CMemOp::Store, RT_F64, mem);
  if (save_old)
    out.Bytes(0x48, 0x8B, 0xC2); // MOV RAX,RDX
  return true;
}

bool ICCopyTemplate(CCodeOut &out, CmpTemplate id, bool dont_push_pop)
{
  if (id >= CMP_TEMPLATE_COUNT) {
    out.failed = true;
    return false;
  }
  const auto *table =
      dont_push_pop ? CMP_TEMPLATES_DONT_PUSH_POP : CMP_TEMPLATES;
  uint32_t start = table[id], end = table[id + 1];
  if (start < sizeof(uint32_t) * (CMP_TEMPLATE_COUNT + 1) || end <= start ||
      end > table[CMP_TEMPLATE_COUNT] || end - start > 128) {
    out.failed = true;
    return false;
  }
  auto *bytes = reinterpret_cast<const uint8_t *>(table);
  for (auto i=start;i<end;i++)
    out.Bytes(bytes[i]);
  return true;
}

bool ICFTemplateFun(CCodeOut &out, CICode op, CRawType type, bool dont_push_pop)
{
  CmpTemplate id;
  switch (op) {
    case IC_SQR:  id=CMP_TEMPLATE_SQR; break;
    case IC_ABS:  id=CMP_TEMPLATE_ABS; break;
    case IC_SQRT: id=CMP_TEMPLATE_SQRT; break;
    case IC_SIN:  id=CMP_TEMPLATE_SIN; break;
    case IC_COS:  id=CMP_TEMPLATE_COS; break;
    case IC_TAN:  id=CMP_TEMPLATE_TAN; break;
    case IC_ATAN: id=CMP_TEMPLATE_ATAN; break;
    default: return false;
  }
  if (dont_push_pop)
    return ICCopyTemplate(out, id, true);
  // Keep the earlier direct FILD path for existing integer trig operands.
  // New intrinsic operands enter as binary64 values.
  if (type!=RT_F64 && (op==IC_SQRT || op==IC_SIN || op==IC_COS)) {
    out.Bytes(0x50);
    out.FloatMem(0xDF,5,0);
    out.Bytes(0xD9,op==IC_SQRT?0xFA:op==IC_SIN?0xFE:0xFF);
    out.FloatMem(0xDD,3,0);
    out.Bytes(0x58);
  } else {
    out.Convert(type,RT_F64);
    ICCopyTemplate(out,id);
  }
  return true;
}
