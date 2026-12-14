#include "CompilerA.hpp"

bool OptStableStoreValue(const CIntermediateCode *code,uint32_t index,unsigned &budget)
{
  if (!budget)
    return false;
  --budget;
  const auto &node=code[index];
  auto child=[&](uint32_t i) {
    return i<index && OptStableStoreValue(code,i,budget);
  };
  switch (node.code) {
    case IC_IMM_I64: case IC_IMM_F64: case IC_STR_CONST:
    case IC_RBP: case IC_DATA_ADDR: case IC_GLBL_ADDR:
    case IC_FS: case IC_GS:
      return true;
    case IC_DEREF: {
      const auto &address=node.address;
      if (node.local_reg || (address.valid && address.base==NO_IC && address.index==NO_IC))
        return true;
      if (!address.valid)
        return child(node.left);
      return (address.base==NO_IC || child(address.base)) &&
             (address.index==NO_IC || child(address.index));
    }
    case IC_HOLYC_TYPECAST: case IC_TO_I64: case IC_TO_F64: case IC_TO_BOOL:
    case IC_COM: case IC_NOT: case IC_UNARY_MINUS:
    case IC_ADD_CONST: case IC_SUB_CONST: case IC_SHL_CONST: case IC_SHR_CONST:
    case IC_F64_IDENTITY: case IC_F64_PROMOTE:
    case IC_F64_SUBR_CONST: case IC_F64_MUL_CONST:
    case IC_SQR_I64: case IC_SQR_U64: case IC_SQRT:
      return child(node.left);
    case IC_ADD: case IC_SUB: case IC_MUL: case IC_DIV: case IC_MOD:
    case IC_SHL: case IC_SHR: case IC_AND: case IC_OR: case IC_XOR:
      return child(node.left) && child(node.right);
    default:
      return false;
  }
}

// Classify an indexed-IR address without removing its operand nodes. The
// emitter must still evaluate the base before the index, exactly once each.
static bool OptAddrType(const CIntermediateCode &node)
{
  return IsInt(node.type) && TypeSize(node.type)==8 &&
         !node.chain && !node.cmp_link;
}

static bool OptAddrDisp(int64_t &disp,int64_t delta)
{
  if (delta<INT32_MIN || delta>INT32_MAX)
    return false;
  int64_t sum=disp+delta;
  if (sum<INT32_MIN || sum>INT32_MAX)
    return false;
  disp=sum;
  return true;
}

bool OptAddress(const CIntermediateCode *code,uint32_t root,COptAddress &addr,
                int64_t *frame_base)
{
  uint32_t base=root,index=NO_IC;
  uint8_t shift=0;
  int64_t disp=0;
  bool changed=false;
  unsigned depth=0;

  while (++depth<=512) {
    const auto &node=code[base];
    if (!OptAddrType(node))
      return false;
    if (node.code==IC_RBP) {
      const auto base_offset=static_cast<int64_t>(node.data);
      if (!OptAddrDisp(disp,base_offset))
        return false;
      if (frame_base)
        *frame_base=base_offset;
      addr={NO_IC,index,static_cast<int32_t>(disp),shift,true};
      return true;
    }
    if (node.left>=base)
      break;
    if (node.code==IC_HOLYC_TYPECAST &&
        OptAddrType(code[node.left])) {
      // A 64-bit HolyC cast changes the class, not the address bits.
      base=node.left;
      continue;
    }
    if (node.code==IC_ADD_CONST || node.code==IC_SUB_CONST) {
      int64_t delta=static_cast<int64_t>(node.data);
      if (delta<INT32_MIN || delta>INT32_MAX ||
          !OptAddrDisp(disp,node.code==IC_ADD_CONST?delta:-delta))
        return false;
      base=node.left;
      changed=true;
      continue;
    }
    if (node.code==IC_ADD && index==NO_IC && node.right<base &&
        IsInt(code[node.right].type) && !code[node.right].chain &&
        !code[node.right].cmp_link) {
      index=node.right;
      const auto &rhs=code[index];
      if (rhs.code==IC_SHL_CONST && rhs.data<=3 && rhs.left<index &&
          IsInt(code[rhs.left].type) && !code[rhs.left].chain &&
          !code[rhs.left].cmp_link) {
        shift=rhs.data;
        index=rhs.left;
      }
      // Do not extract a second index from the left subtree; that would
      // change operand order or require an additional register.
      base=node.left;
      changed=true;
      continue;
    }
    break;
  }
  if (depth>512 || !changed)
    return false;
  addr={base,index,static_cast<int32_t>(disp),shift,true};
  return true;
}

static bool OptAssignAddress(const CIntermediateCode *code,
                             const CIntermediateCode &target)
{
  if (target.local_reg)
    return true;
  const auto &addr = target.address;
  if (!addr.valid)
    return false;
  // The reference's absolute-address path does not forward the result slot.
  if (addr.base == NO_IC)
    return true;
  auto op = code[addr.base].code;
  return op != IC_GLBL_ADDR && op != IC_DATA_ADDR && op != IC_IMM_I64;
}

static CRawType OptAssignType(CICode op, CRawType left, CRawType right)
{
  if (op == IC_ASSIGN)
    return left == RT_F64 ? RT_F64 : RT_I64;
  if (ICIsBitwiseAssign(op))
    return RT_I64;
  return right;
}

void OptDeadCode(CIntermediateCode *code,uint32_t first,uint32_t &last)
{
  // A label still receives an address, but only a used one ends dead code.
  // Keep assembly and the emitter's stack boundaries in statement order.
  bool dead=false;
  uint32_t prev=NO_IC;
  for (auto i=first;i!=NO_IC;i=code[i].next) {
    auto &node=code[i];
    const auto op=node.code;
    if (op==IC_LABEL) {
      if (node.data)
        dead=false;
    } else if (op==IC_ASM || op==IC_SUB_ENTRY || op==IC_CATCH_ENTRY)
      dead=false;
    else if (op==IC_RET)
      dead=true;
    else if (dead) {
      // IC_RETURN_VAL includes the reference's jump to lb_leave.
      if ((op==IC_JMP || op==IC_SUB_CALL || op==IC_RETURN_VAL) &&
          node.right!=NO_IC && code[node.right].data)
        --code[node.right].data;
      code[prev].next=node.next;
      continue;
    } else if (op==IC_JMP || op==IC_RETURN_VAL)
      dead=true;
    prev=i;
  }
  last=prev;
}

void OptPass4(CCodeCtrl &coc)
{
  OptDeadCode(coc.code,coc.first,coc.last);
  OptPass4(coc.code,coc.Count());
}

static bool OptNonPtrReg(uint8_t reg)
{
  return reg==12 || reg==13; // REGG_LOCAL_NON_PTR_VARS
}

static void OptBranchField(CIntermediateCode *code,uint32_t index)
{
  auto &load=code[index];
  if (load.code!=IC_DEREF || load.local_reg || !IsInt(load.type) ||
      load.left>=index || load.chain || load.cmp_link)
    return;
  COptAddress addr;
  if (!OptAddress(code,load.left,addr) || addr.index!=NO_IC || addr.base==NO_IC)
    return;
  const auto base=code[addr.base].code;
  if (base==IC_GLBL_ADDR || base==IC_DATA_ADDR)
    load.address=addr;
}

void OptPass4(CIntermediateCode *code,uint32_t count)
{
  bool safe=true;
  for (uint32_t i=0;i<count;i++) {
    code[i].address={};
    // Address folding can replace ADD/SHL with LEA or a memory operand.
    // Retain the existing flag-producing sequence around explicit flag
    // reads and inline assembly.
    const auto op=code[i].code;
    if ((op==IC_ASM && !code[i].asm_reg_safe) ||
        (ICExplicitProcessorState(code[i]) && op!=IC_GET_RAX && op!=IC_SET_RAX))
      safe=false;
  }
  if (!safe) {
    // The branch's TEST or CMP supplies the flags. A constant field
    // displacement can stay in that instruction even around inline asm.
    // In particular, TEST byte [RIP+disp32],imm8 leaves RAX alone.
    for (uint32_t i=0;i<count;i++) {
      const auto &br=code[i];
      if ((br.code!=IC_BR_ZERO && br.code!=IC_BR_NOT_ZERO) || br.left>=i)
        continue;
      const auto &arg=code[br.left];
      if (arg.code==IC_AND || ICIsComparison(arg.code)) {
        if (arg.left<br.left)
          OptBranchField(code,arg.left);
        if (arg.right<br.left)
          OptBranchField(code,arg.right);
      } else
        OptBranchField(code,br.left);
    }
    return;
  }
  for (uint32_t i=0;i<count;i++) {
    auto &node=code[i];
    if (node.code==IC_DEREF && !node.local_reg && node.left<i &&
        TypeSize(node.type))
      OptAddress(code,node.left,node.address);
    else if (IC_BT<=node.code && node.code<=IC_LBTC && node.left<i) {
      // OptIC4 excludes REGG_LOCAL_NON_PTR_VARS from a displaced LEA.
      COptAddress addr;
      if (OptAddress(code,node.left,addr)) {
        const auto base=addr.base==NO_IC?0:ICLocalReg(code[addr.base]);
        if (addr.index!=NO_IC || !OptNonPtrReg(base))
          node.address=addr;
      }
    } else if ((node.code==IC_ADD_CONST || node.code==IC_SUB_CONST) && node.left<i) {
      const auto &base=code[node.left];
      // OptIC4 uses LEA for a constant displacement from a pointer register.
      const auto reg=ICLocalReg(base);
      if (reg && !OptNonPtrReg(reg) && base.cls && base.cls->ptr_stars_cnt)
        OptAddress(code,i,node.address);
    }
  }
  for (uint32_t i = 1; i < count; i++) {
    const auto &use = code[i];
    if (use.right != i - 1 || use.left >= i - 1 || use.locked)
      continue;
    auto &rhs = code[use.right];
    if ((rhs.code != IC_ASSIGN && !ICIsCompoundAssign(rhs.code)) ||
        rhs.left >= use.right || rhs.locked)
      continue;
    auto type = OptAssignType(use.code, code[use.left].type, rhs.type);
    // OptPass4.HC forwards the assignment destination to the following
    // RHS consumer. OptPass789A.HC writes the result conversion to that slot.
    if ((type == RT_F64) != (rhs.type == RT_F64) &&
        OptAssignAddress(code, code[rhs.left]))
      rhs.type = type;
  }
}
