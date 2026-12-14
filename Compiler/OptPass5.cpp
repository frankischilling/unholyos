#include "CompilerA.hpp"

static bool OptRhsOpcode(CICode op)
{
  switch (op) {
    case IC_ADD: case IC_SUB: case IC_MUL:
    case IC_DIV: case IC_MOD: case IC_SHL: case IC_SHR:
    case IC_AND: case IC_OR: case IC_XOR:
      return true;
    default:
      return ICIsComparison(op);
  }
}

static bool OptRhsInt(const CIntermediateCode &node)
{
  return IsInt(node.type) && !node.chain && !node.cmp_link;
}

bool OptAndBranchImm(const CIntermediateCode *code,const CIntermediateCode &node,
                    uint32_t &operand,uint64_t &mask)
{
  if (node.code!=IC_AND || !OptRhsInt(node) || node.locked)
    return false;
  if (node.right==NO_IC) {
    // OptPass02 stores the mask for unsigned power-of-two remainders
    // on the AND node. A wide mask still needs the full value operation.
    operand=node.left;
    mask=node.data;
    return mask<=UINT32_MAX && OptRhsInt(code[operand]);
  }
  const bool swap=code[node.left].code==IC_IMM_I64;
  const auto &literal=code[swap?node.left:node.right];
  operand=swap?node.right:node.left;
  if (literal.code!=IC_IMM_I64 ||
      (literal.data>UINT32_MAX && !ICSingleBit(literal.data)) ||
      !OptRhsInt(literal) || !OptRhsInt(code[operand]))
    return false;
  mask=literal.data;
  return true;
}

void OptPass5(CIntermediateCode *code,uint32_t count)
{
  bool safe=true;
  for (uint32_t i=0;i<count;i++) {
    code[i].rhs={};
    if (code[i].code==IC_ASM || ICExplicitProcessorState(code[i]))
      safe=false;
  }
  if (!safe)
    return;

  // The reference substitutes stack arguments with MOV/REG operands.
  // Keep the indexed tree intact, and select only RHS operands whose
  // evaluation can occur directly at the final arithmetic operation.
  for (uint32_t i=0;i<count;i++) {
    auto &node=code[i];
    if (!OptRhsOpcode(node.code) || !OptRhsInt(node) ||
        node.left>=i || node.right>=i)
      continue;
    const auto &left=code[node.left],&right=code[node.right];
    if (!OptRhsInt(left) || !OptRhsInt(right))
      continue;
    if (right.code==IC_IMM_I64 &&
        right.data==uint64_t(int64_t(int32_t(right.data)))) {
      node.rhs={COptRhsKind::Imm32,static_cast<int32_t>(right.data),0};
      continue;
    }
    // A promoted narrow variable retains its full register value.
    if (const auto reg=ICLocalReg(right)) {
      node.rhs={COptRhsKind::Reg,0,reg};
      continue;
    }
    if (right.code!=IC_DEREF || TypeSize(right.type)!=8)
      continue;
    const auto &addr=right.address;
    if (!addr.valid)
      continue;
    if (addr.base==NO_IC && addr.index==NO_IC &&
        (addr.shift || right.left>=node.right || code[right.left].code!=IC_RBP ||
         code[right.left].data!=uint64_t(int64_t(addr.disp))))
      continue;
    // Direct frame and register addresses can read the RHS after the left
    // operand runs, including any mutations it makes to the addressed data.
    CDirectAddress direct;
    if (DirectAddress(code,right,direct))
      node.rhs={COptRhsKind::Memory,direct.disp,direct.base,direct.index,direct.shift};
  }
}
