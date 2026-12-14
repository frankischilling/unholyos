#include "CompilerA.hpp"

static bool OptStackBinary(CICode op)
{
  switch (op) {
    case IC_ADD: case IC_SUB: case IC_MUL: case IC_DIV: case IC_MOD:
    case IC_AND: case IC_OR: case IC_XOR: case IC_SHL: case IC_SHR:
      return true;
    default:
      return ICIsComparison(op);
  }
}

static bool OptStackInt(const CIntermediateCode &node)
{
  return IsInt(node.type) && !node.chain && !node.cmp_link;
}

// Only inspect operands the emitter can actually evaluate. In particular,
// the right field of a constant operation is not a second expression.
// Bound work even for an unusually deep or heavily shared operand DAG.
static bool OptR9Safe(const CIntermediateCode *code,uint32_t i,
                      unsigned depth,unsigned &budget)
{
  if (depth>=512 || !budget)
    return false;
  --budget;
  const auto &node=code[i];
  if (!OptStackInt(node))
    return false;
  auto child=[&](uint32_t index) {
    return index<i && OptR9Safe(code,index,depth+1,budget);
  };
  if (node.code==IC_AND && node.right==NO_IC)
    return child(node.left);
  switch (node.code) {
    case IC_IMM_I64:
    case IC_RBP:
    case IC_DATA_ADDR:
    case IC_GLBL_ADDR:
    case IC_ABS_ADDR:
    case IC_ASM_ADDR_SLOT:
      return true;
    case IC_CALL: case IC_CALL_INDIRECT:
      // The emitter spills the live lowest virtual stack slot before
      // target/argument evaluation and restores it after call cleanup.
      return node.data && !OptContextTransfer(node);
    case IC_DEREF: {
      if (node.local_reg)
        return ICLocalReg(node);
      const auto &addr=node.address;
      if (!addr.valid)
        return child(node.left);
      return addr.shift<=3 && (addr.index!=NO_IC || !addr.shift) &&
             (addr.base==NO_IC || child(addr.base)) &&
             (addr.index==NO_IC || child(addr.index));
    }
    case IC_ADD_CONST: case IC_SUB_CONST:
    case IC_SHL_CONST: case IC_SHR_CONST:
    case IC_COM: case IC_NOT: case IC_UNARY_MINUS:
    case IC_HOLYC_TYPECAST: case IC_TO_I64: case IC_SQR_I64:
    case IC_SQR_U64: case IC_ABS_I64: case IC_SIGN_I64:
    case IC_TO_BOOL: case IC_TOUPPER: case IC_BSF: case IC_BSR:
      return child(node.left);
    // Do not keep R9 live through a potentially trapping divide.
    case IC_DIV: case IC_MOD:
      return false;
    default:
      if (!OptStackBinary(node.code))
        return false;
      // Pass5 can emit a folded RHS directly. Conservatively validate the
      // original operand too, so the generic fallback is equally safe.
      switch (node.rhs.kind) {
        case COptRhsKind::Stack:
        case COptRhsKind::Imm32:
        case COptRhsKind::Memory:
          break;
        case COptRhsKind::Reg:
          if (node.rhs.reg>=16 || !(OPT_LOCAL_REGS&(1U<<node.rhs.reg)))
            return false;
          break;
        default:
          return false;
      }
      return child(node.left) && child(node.right);
  }
}

void OptPass6(CIntermediateCode *code,uint32_t count,CHashFun *fun,
              bool no_reg_var)
{
  constexpr uint32_t r9_mask=1U<<9; // REGG_STK_TMP in KernelA.HH.
  bool safe=(!fun || !(fun->cls.flags&FF_DOT_DOT_DOT)) && !no_reg_var;
  unsigned sub_depth=0;
  for (uint32_t i=0;i<count;i++) {
    code[i].stack_reg=false;
    switch (code[i].code) {
      case IC_SUB_CALL: case IC_SUB_ENTRY: case IC_RET:
        if (!OptSubSwitch(code,count,code[i],sub_depth))
          safe=false;
        break;
      case IC_ASM:
        if (!code[i].asm_reg_safe)
          safe=false;
        break;
      case IC_ASM_ADDR: case IC_GET_LABEL:
      case IC_CALL_TRY: case IC_CATCH_ENTRY:
        safe=false;
        break;
      default:
        if (OptContextTransfer(code[i]) || ICExplicitProcessorState(code[i]))
          safe=false;
        break;
    }
  }
  if (!safe || sub_depth)
    return;

  // Like OptPass6Lag, use R9 for the lowest virtual stack slot. A nested
  // selected expression uses its ordinary stack path while R9 is live;
  // an opaque call spills R9 before its own argument evaluation.
  bool used=false;
  for (uint32_t i=0;i<count;i++) {
    auto &node=code[i];
    if (!OptStackBinary(node.code) || !OptStackInt(node) ||
        node.rhs.kind!=COptRhsKind::Stack || node.left>=i || node.right>=i ||
        !OptStackInt(code[node.left]) || !OptStackInt(code[node.right]))
      continue;
    unsigned budget=512;
    if (OptR9Safe(code,node.right,0,budget)) {
      node.stack_reg=true;
      used=true;
    }
  }
  if (fun && used) {
    // Other compiler passes may already account for R9. Only add bits.
    fun->used_reg_mask|=r9_mask;
    fun->clobbered_reg_mask|=r9_mask;
  }
}
