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

static COptRhs OptDirectArg(const CIntermediateCode *code,uint32_t i,uint32_t op,bool left)
{
  const auto &arg=code[i];
  // A promoted narrow variable retains its full register value.
  if (const auto reg=ICLocalReg(arg))
    return {COptRhsKind::Reg,0,reg,16,0,left};
  if (arg.code!=IC_DEREF || arg.left>=i || (!left && TypeSize(arg.type)!=8))
    return {};
  const auto &addr=arg.address;
  const auto base=addr.valid?addr.base:arg.left;
  if (left && base<op && addr.index==NO_IC &&
      (code[base].code==IC_GLBL_ADDR || code[base].code==IC_DATA_ADDR))
    return {COptRhsKind::Memory,addr.disp,CMEM_RIP,16,0,true};
  // OptIC4 turns a bare register pointer into MDF_DISP with displacement zero.
  if (!addr.valid) {
    if (const auto reg=ICLocalReg(code[base]); reg && TypeSize(code[base].type)==8)
      return {COptRhsKind::Memory,0,reg,16,0,left};
    return {};
  }
  if ((addr.base!=NO_IC && addr.base>=op) ||
      (addr.index!=NO_IC && addr.index>=op) || addr.shift>3)
    return {};
  if (addr.base==NO_IC && addr.index==NO_IC &&
      (addr.shift || code[arg.left].code!=IC_RBP ||
       code[arg.left].data!=uint64_t(int64_t(addr.disp))))
    return {};
  CDirectAddress direct;
  if (!DirectAddress(code,arg,direct))
    return {};
  return {COptRhsKind::Memory,direct.disp,direct.base,direct.index,direct.shift,left};
}

void OptPass5(CIntermediateCode *code,uint32_t count)
{
  bool safe=true;
  for (uint32_t i=0;i<count;i++) {
    code[i].rhs={};
    if ((code[i].code==IC_ASM && !code[i].asm_reg_safe) ||
        ICExplicitProcessorState(code[i]))
      safe=false;
  }
  if (!safe)
    return;

  // OptPass5 removes MOV and REG producers on either side. A remaining
  // producer runs before the operator reads the folded argument.
  for (uint32_t i=0;i<count;i++) {
    auto &node=code[i];
    // IC_PUSH_CMP preserves the middle operand. Its direct loads still
    // belong to the comparison, even when we keep both operand nodes.
    if ((node.chain || node.cmp_link) && ICIsComparison(node.code) &&
        node.left<i && node.right<i) {
      auto record=[&](uint32_t index) {
        auto &arg=code[index];
        if (arg.code==IC_IMM_I64 ||
            OptDirectArg(code,index,i,true).kind!=COptRhsKind::Stack)
          arg.line_num=node.line_num;
      };
      record(node.left);
      record(node.right);
    }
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
    node.rhs=OptDirectArg(code,node.right,i,false);
    if (node.rhs.kind==COptRhsKind::Stack && !node.locked && !node.asm_distance)
      node.rhs=OptDirectArg(code,node.left,i,true);
  }
}
