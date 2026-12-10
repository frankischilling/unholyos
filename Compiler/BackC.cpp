#include "CompilerB.hpp"
#include "../Kernel/KCfg.hpp"
#include <bit>

static void FunAddress(CCodeOut &out, const CHashFun &fun, bool indirect)
{
  if (out.AOT()) {
    if (fun.ext_lst)
      out.RelAddress(fun.ext_lst);
    else {
      const auto &sym = fun.cls.sym;
      const char *name = sym.import_name;
      if (!name && (fun.cls.flags & FF__EXTERN))
        name = sym.hash.str;
      out.RelAddress(&fun, name);
    }
  } else
    out.MoveRAX(indirect ? reinterpret_cast<uintptr_t>(&fun.exe_addr)
                         : reinterpret_cast<uintptr_t>(fun.exe_addr));
}

static void FunCall(CCodeOut &out,CHashFun &fun)
{
  if (!out.AOT()) {
    const bool indirect=fun.cls.flags&CF_EXTERN;
    out.JitCall(indirect?reinterpret_cast<uintptr_t>(&fun.exe_addr):
                         reinterpret_cast<uintptr_t>(fun.exe_addr),indirect);
  } else if (fun.cls.sym.hash.type & HTF_IMPORT)
    out.ImportCall(fun.cls.sym);
  else if (!fun.ext_lst && !fun.cls.sym.import_name &&
             !(fun.cls.flags&FF__EXTERN))
    out.RelCall(&fun);
  else {
    FunAddress(out,fun,false);
    out.Bytes(0xFF,0xD0); // CALL RAX
  }
}

static bool Emit(CCodeOut &out,const CIntermediateCode *code,uint32_t index,
                 unsigned depth=0,unsigned stack_slots=0);

static bool EmitAddress(CCodeOut &out,const CIntermediateCode *code,
                        const CIntermediateCode &target,CMemOp op,
                        unsigned depth,unsigned stack_slots,uint8_t group=0);

static bool FrameAddress(const COptAddress &addr)
{
  return addr.valid && addr.base==NO_IC && addr.index==NO_IC;
}

static bool FloatOp(const CIntermediateCode &node)
{
  if (node.type!=RT_F64) return false;
  switch (node.code) {
    case IC_ADD: case IC_SUB: case IC_MUL: case IC_DIV:
    case IC_ADD_CONST: case IC_SUB_CONST: case IC_F64_SUBR_CONST: case IC_F64_MUL_CONST:
    case IC_SIN: case IC_COS: case IC_SQRT:
      return true;
    default:
      return false;
  }
}

static bool FltMemOperand(const CIntermediateCode *code,const CIntermediateCode &node)
{
  if (node.code!=IC_DEREF || node.type!=RT_F64 || node.local_reg ||
      !node.address.valid || node.address.index!=NO_IC)
    return false;
  if (node.address.base==NO_IC)
    return true;
  const auto &base=code[node.address.base];
  return base.code==IC_DEREF && (base.local_reg || FrameAddress(base.address));
}

static bool FltConst(const CIntermediateCode &node,uint64_t &bits)
{
  if (node.code==IC_IMM_F64)
    bits=node.data;
  else if (node.code==IC_IMM_I64 && IsInt(node.type))
    bits=F64FromI64(node.data); // OptPass3.HC promotes integer literals.
  else
    return false;
  return true;
}

static bool FltMemoryChain(const CIntermediateCode *code,uint32_t index,unsigned &budget)
{
  if (index==NO_IC || !budget)
    return false;
  --budget;
  const auto &node=code[ICF64Value(code,index)];
  uint64_t bits;
  if (FltConst(node,bits) || FltMemOperand(code,node))
    return true;
  if (!FloatOp(node) || !FltMemoryChain(code,node.left,budget))
    return false;
  return node.right==NO_IC || FltMemoryChain(code,node.right,budget);
}

// BackFA.HC links adjacent x87 operations. A store to an F64 variable or
// the argument stack rounds the result, while FISTTP consumes ST0 directly.
static bool EmitFloat(CCodeOut &out,const CIntermediateCode *code,uint32_t index,
                      unsigned depth,unsigned slots)
{
  if (depth>=512) return false;
  index=ICF64Value(code,index);
  const auto &node=code[index];
  if (node.code==IC_F64_PROMOTE)
    return EmitFloat(out,code,node.left,depth+1,slots);
  uint64_t bits;
  if (FltConst(node,bits)) {
    if (auto op=ICBuiltInFloatConst(bits,GetOptionCpp(OPTf_NO_BUILTIN_CONST)))
      out.Bytes(op&255,op>>8);
    else
      out.FloatConstant(0xDD,0,bits); // FLD
    return true;
  }
  if (node.code==IC_DEREF && node.type==RT_F64 && !node.local_reg)
    return EmitAddress(out,code,node,CMemOp::FltLoad,depth+1,slots);
  if (!FloatOp(node)) {
    if (!Emit(out,code,index,depth,slots)) return false;
    out.Bytes(0x50); // PUSH RAX
    if (node.type==RT_F64) out.FloatMem(0xDD,0,0); // FLD
    else out.FloatMem(0xDF,5,0); // FILD
    out.Bytes(0x58);
    return true;
  }
  CCodeOut::CSourceLine line(out,node.line_num);
  const auto op=node.code;
  if (op==IC_SIN || op==IC_COS || op==IC_SQRT) {
    if (!EmitFloat(out,code,node.left,depth+1,slots)) return false;
    out.Bytes(0xD9,op==IC_SIN ? 0xFE : op==IC_COS ? 0xFF : 0xFA);
    return true;
  }
  if (op==IC_ADD_CONST || op==IC_SUB_CONST ||
      op==IC_F64_SUBR_CONST || op==IC_F64_MUL_CONST) {
    const auto arithmetic=op==IC_ADD_CONST?IC_ADD:op==IC_F64_MUL_CONST?IC_MUL:IC_SUB;
    const bool reverse=op==IC_F64_SUBR_CONST;
    const auto builtin=ICBuiltInFloatConst(node.data,GetOptionCpp(OPTf_NO_BUILTIN_CONST));
    const auto &left=code[ICF64Value(code,node.left)];
    if (builtin && FltMemOperand(code,left)) {
      out.Bytes(builtin&255,builtin>>8);
      return EmitAddress(out,code,left,CMemOp::FltArith,depth+1,slots,
                         FltArithGroup(arithmetic,!reverse));
    }
    if (!EmitFloat(out,code,node.left,depth+1,slots)) return false;
    if (builtin) {
      out.Bytes(builtin&255,builtin>>8);
      out.Bytes(0xDE,0xC1+8*FltArithGroup(arithmetic,!reverse));
    } else
      out.FloatConstant(0xDC,FltArithGroup(arithmetic,reverse),node.data);
    return true;
  }
  const auto &left=code[ICF64Value(code,node.left)],&right=code[ICF64Value(code,node.right)];
  if (FltMemOperand(code,right)) {
    if (!EmitFloat(out,code,node.left,depth+1,slots)) return false;
    return EmitAddress(out,code,right,CMemOp::FltArith,depth+1,slots,
                       FltArithGroup(op,false));
  }
  unsigned chain_budget=32;
  CDirectAddress left_address;
  if (FloatOp(right) && left.type==RT_F64 &&
      (FltMemOperand(code,left) || DirectAddress(code,left,left_address)) &&
      FltMemoryChain(code,node.right,chain_budget)) {
    // ICFOp can keep the right expression in ST0 and take the left from memory.
    if (!EmitFloat(out,code,node.right,depth+1,slots)) return false;
    return EmitAddress(out,code,left,CMemOp::FltArith,depth+1,slots,
                       FltArithGroup(op,true));
  }
  uint64_t left_bits,right_bits;
  const bool left_const=FltConst(left,left_bits);
  const bool right_const=FltConst(right,right_bits);
  const bool no_builtin_const=(left_const || right_const) && GetOptionCpp(OPTf_NO_BUILTIN_CONST);
  const auto right_builtin=right_const?ICBuiltInFloatConst(right_bits,no_builtin_const):0;
  // ICFOp loads the built-in first and uses the other operand from memory.
  if (right_builtin && FltMemOperand(code,left)) {
    out.Bytes(right_builtin&255,right_builtin>>8);
    return EmitAddress(out,code,left,CMemOp::FltArith,depth+1,slots,
                       FltArithGroup(op,true));
  }
  // ICFOp takes an ordinary literal directly as a memory operand.
  if (right_const && !right_builtin) {
    if (!EmitFloat(out,code,node.left,depth+1,slots)) return false;
    out.FloatConstant(0xDC,FltArithGroup(op,false),right_bits);
    return true;
  }
  if (left_const && FloatOp(right) && !ICBuiltInFloatConst(left_bits,no_builtin_const)) {
    if (!EmitFloat(out,code,node.right,depth+1,slots)) return false;
    out.FloatConstant(0xDC,FltArithGroup(op,true),left_bits);
    return true;
  }
  const bool left_f64=left.type==RT_F64 || left_const;
  const bool right_f64=right.type==RT_F64 || right_const;
  const bool simple=(right_f64 || !FloatOp(left)) &&
      (right.code==IC_IMM_F64 || right.code==IC_IMM_I64 ||
       (right.code==IC_DEREF && (right.local_reg || FrameAddress(right.address))));
  if (simple) {
    if (!EmitFloat(out,code,node.left,depth+1,slots) ||
        !EmitFloat(out,code,node.right,depth+1,slots)) return false;
    // FADDP, FMULP, FSUBP or FDIVP ST1,ST0.
    out.Bytes(0xDE,0xC1+8*FltArithGroup(op,true));
  } else {
    // A runtime integer conversion starts a new x87 chain in OptPass789A.HC.
    // Also save the left value before a right operand with side effects.
    if (left_const)
      out.MoveRAX(left_bits);
    else if (!Emit(out,code,node.left,depth+1,slots))
      return false;
    out.Bytes(0x50); // PUSH RAX
    if (!left_f64 && FloatOp(right)) {
      if (!Emit(out,code,node.right,depth+1,slots+1)) return false;
      out.FloatMem(0xDF,5,0); // FILD
      out.Bytes(0x48,0x89,0x04,0x24); // MOV [RSP],RAX
      out.FloatMem(0xDC,FltArithGroup(op,false),0);
    } else {
      if (!EmitFloat(out,code,node.right,depth+1,slots+1)) return false;
      if (left_f64)
        out.FloatMem(0xDC,FltArithGroup(op,true),0);
      else {
        out.FloatMem(0xDF,5,0); // FILD
        out.Bytes(0xDE,0xC1+8*FltArithGroup(op,false));
      }
    }
    out.Bytes(0x58); // POP RAX
  }
  return true;
}

enum class CValueUse { Value, ToI64, Convert };

static bool ForwardLoad(const CIntermediateCode *code,
                        const CIntermediateCode &source)
{
  if (source.code!=IC_DEREF)
    return false;
  if (source.local_reg)
    return true;
  // A cast used to take a frame address can still fold in the emitter.
  // The reference's address expression stays a separate producer here.
  const auto &address=code[source.left];
  if (address.code==IC_HOLYC_TYPECAST)
    return false;
  const auto &addr=source.address;
  // OptPass4.HC folds SIB operands with a full-width register index.
  // An address component loaded from memory still needs its own producer.
  if (addr.valid && addr.index!=NO_IC) {
    const auto &index=code[addr.index];
    if (!index.local_reg || TypeSize(index.type)!=8)
      return false;
  }
  const auto base=addr.valid?addr.base:source.left;
  if (base==NO_IC)
    return true;
  const auto &node=code[base];
  return node.local_reg || node.code==IC_RBP || node.code==IC_GLBL_ADDR ||
         node.code==IC_DATA_ADDR || (node.code==IC_IMM_I64 && node.data<=INT32_MAX);
}

static bool EmitValue(CCodeOut &out,const CIntermediateCode *code,uint32_t index,
                      unsigned depth,unsigned slots,CRawType type,
                      CValueUse use=CValueUse::Value)
{
  index=ICF64Value(code,index);
  const auto &node=code[index];
  if (node.code==IC_F64_PROMOTE) {
    const auto &source=code[node.left];
    if (!Emit(out,code,node.left,depth+1,slots)) return false;
    // IC_TO_I64 in OptPass012.HC removes the source's pending promotion.
    if (use==CValueUse::ToI64)
      return true;
    // OptPass4/5 forward a load to the operation and choose RES_TO_INT
    // before RES_TO_F64. Other producers keep their promoted result bits.
    if (use==CValueUse::Convert && IsInt(type) && ForwardLoad(code,source))
      out.Convert(RT_F64,type);
    else
      out.Convert(source.type,RT_F64);
    return true;
  }
  if (FloatOp(node) && !IsVoid(type)) {
    if (!EmitFloat(out,code,index,depth,slots)) return false;
    out.Bytes(0x50);
    if (use==CValueUse::ToI64) {
      // ICToI64 sees its argument after the call's F64 result boundary.
      out.FloatMem(0xDD,3,0); // FSTP
      out.FloatMem(0xDD,0,0); // FLD
    }
    out.FloatMem(0xDD,type==RT_F64 ? 3 : 1,0); // FSTP or FISTTP
    out.Bytes(0x58);
  } else {
    if (!Emit(out,code,index,depth,slots)) return false;
    out.Convert(code[index].type,type);
  }
  return true;
}

static bool EmitArg(CCodeOut &out,const CIntermediateCode *code,uint32_t index,
                    unsigned depth,unsigned slots,CRawType type)
{
  if (depth>=512)
    return false;
  index=ICF64Value(code,index);
  const auto &node=code[index];
  if (FloatOp(node) && type==RT_F64) {
    if (!EmitFloat(out,code,index,depth,slots))
      return false;
    CCodeOut::CSourceLine line(out,node.line_num);
    out.Bytes(0x48,0x83,0xEC,0x08); // SUB RSP,8
    out.FloatMem(0xDD,3,0); // FSTP qword [RSP]
    out.Bytes(0x5B,0x53); // ICPop(MDF_STK) transfers the result through RBX.
    return true;
  }
  // BackLib.HC::ICPush can pass a ready operand without using RAX.
  // Keep the expression path for operands that need work or conversion.
  if ((node.type==RT_F64)==(type==RT_F64)) {
    CCodeOut::CSourceLine line(out,node.line_num);
    if (node.code==IC_IMM_I64 || node.code==IC_IMM_F64) {
      out.PushImm(node.data);
      return true;
    }
    if (node.code==IC_STR_CONST) {
      out.PushStringAddress(node.right);
      return !out.failed;
    }
    if (!out.AOT()) {
      if (const auto *address=RipSymbol(code,index,false)) {
        out.PushImm(reinterpret_cast<uintptr_t>(address));
        return true;
      }
    }
    if (node.code==IC_DEREF) {
      if (const auto reg=ICLocalReg(node)) {
        out.PushReg(reg);
        return true;
      }
      if (!node.local_reg) {
        const auto &addr=node.address;
        CDirectAddress direct;
        if (DirectAddress(code,node,direct)) {
          out.PushMem(node.type,direct.base,direct.index,direct.shift,direct.disp);
          return !out.failed;
        }
        if (addr.index==NO_IC) {
          const auto base_index=addr.valid?addr.base:node.left;
          if (const auto *symbol=RipSymbol(code,base_index,out.AOT());
              symbol && out.PushRip(node.type,symbol,addr.disp))
            return !out.failed;
        }
      }
    }
  }
  if (!EmitValue(out,code,index,depth,slots,type))
    return false;
  out.PushReg(0);
  return true;
}

static bool EmitLocalRegAssign(CCodeOut &out,const CIntermediateCode *code,
                                const CIntermediateCode &node,bool used)
{
  if (node.code!=IC_ASSIGN || node.locked)
    return false;
  const auto &target=code[node.left],&source=code[node.right];
  if (!target.local_reg || node.type!=target.type ||
      !IsInt(target.type) || !IsInt(source.type))
    return false;
  CDirectAddress direct;
  const bool memory=DirectAddress(code,source,direct);
  if (!memory && !source.local_reg && source.code!=IC_IMM_I64)
    return false;

  // ICAssign writes the destination register directly. ICMov drops a self-copy.
  CCodeOut::CSourceLine line(out,node.line_num);
  if (memory) {
    CCodeOut::CSourceLine source_line(out,source.line_num);
    out.Memory(CMemOp::Load,source.type,direct.base,direct.index,direct.shift,
               direct.disp,target.local_reg);
  } else if (source.code==IC_IMM_I64)
    out.MoveImmediate(target.local_reg,source.data);
  else if (target.local_reg!=source.local_reg)
    out.LocalMove(target.local_reg,source.local_reg);
  if (used)
    out.LocalLoad(target.local_reg);
  return true;
}

static bool EmitDirectMemAssign(CCodeOut &out,const CIntermediateCode *code,
                                 const CIntermediateCode &node)
{
  if (node.code!=IC_ASSIGN || node.locked)
    return false;
  const auto &target=code[node.left],&source=code[node.right];
  auto reg=ICLocalReg(source);
  CDirectAddress dst,src;
  if (node.type!=target.type || !IsInt(target.type) || !IsInt(source.type) ||
      !DirectAddress(code,target,dst) || (!reg && !DirectAddress(code,source,src)))
    return false;

  // ICMov stages a memory source through RBX and leaves RAX alone.
  CCodeOut::CSourceLine line(out,node.line_num);
  if (!reg) {
    reg=3;
    CCodeOut::CSourceLine source_line(out,source.line_num);
    out.Memory(CMemOp::Load,source.type,src.base,src.index,src.shift,src.disp,reg);
  }
  out.Memory(CMemOp::Store,target.type,dst.base,dst.index,dst.shift,dst.disp,reg);
  return true;
}

static bool EmitMemImmediateAssign(CCodeOut &out,const CIntermediateCode *code,
                                   const CIntermediateCode &node,bool used)
{
  if (node.code!=IC_ASSIGN || node.locked)
    return false;
  const auto &target=code[node.left],&source=code[node.right];
  if (target.local_reg || node.type!=target.type || !IsInt(target.type) ||
      source.code!=IC_IMM_I64 || !IsInt(source.type))
    return false;
  COptAddress address=target.address;
  if (!address.valid)
    OptAddress(code,target.left,address);
  CDirectAddress direct{5,16,0,address.disp};
  if (!FrameAddress(address) && (used || !DirectAddress(code,target,direct)))
    return false;

  CCodeOut::CSourceLine line(out,node.line_num);
  const auto width=TypeSize(target.type);
  const auto value=int64_t(source.data);
  // ICMov uses a sign-extended imm32 for qwords or stages the literal in RBX.
  if (width<8 || (INT32_MIN<=value && value<=INT32_MAX)) {
    out.Memory(CMemOp::StoreImm,target.type,direct.base,direct.index,direct.shift,
               direct.disp);
    out.Immediate(source.data,width==8?4:width);
  } else {
    out.MoveImmediate(3,source.data);
    out.Memory(CMemOp::Store,target.type,direct.base,direct.index,direct.shift,
               direct.disp,3);
  }
  if (used)
    out.Memory(CMemOp::Load,target.type,5,16,0,address.disp);
  return true;
}

static bool EmitRaxAssign(CCodeOut &out,const CIntermediateCode *code,
                          const CIntermediateCode &node,bool used)
{
  const bool plain=node.code==IC_ASSIGN;
  if ((!plain && !ICIsCompoundAssign(node.code)) ||
      node.locked || code[node.right].code!=IC_GET_RAX)
    return false;
  const auto &target=code[node.left];
  if (!TypeSize(target.type) || node.type!=target.type ||
      (!plain && !IsInt(target.type)))
    return false;

  if (target.local_reg) {
    CCodeOut::CSourceLine line(out,node.line_num);
    if (plain)
      out.LocalStore(target.local_reg);
    else if (!ICRaxCompound(out,node.code,target.type,nullptr,0,used,target.local_reg))
      out.failed=true;
    return true;
  }

  // OptPass4.HC folds frame and RIP-relative destinations into ICF_BY_VAL.
  // BackC.HC::ICAssign then stores the incoming RAX at the destination width.
  COptAddress address=target.address;
  if (!address.valid)
    OptAddress(code,target.left,address);
  const bool frame=FrameAddress(address);
  if (address.index!=NO_IC)
    return false;
  const auto *symbol=frame?nullptr:
      RipSymbol(code,address.valid?address.base:target.left,out.AOT());
  if (!frame && (!symbol || !out.RipAddressable(symbol,address.disp)))
    return false;
  CCodeOut::CSourceLine line(out,node.line_num);
  if (plain) {
    out.Convert(RT_I64,target.type);
    if (frame) {
      out.Memory(CMemOp::Store,target.type,5,16,0,address.disp);
      if (used)
        out.Memory(CMemOp::Load,target.type,5,16,0,address.disp);
    } else {
      if (!out.RipMemory(CMemOp::Store,target.type,symbol,address.disp))
        out.failed=true;
      if (used && !out.RipMemory(CMemOp::Load,target.type,symbol,address.disp))
        out.failed=true;
    }
  } else if (!ICRaxCompound(out,node.code,target.type,symbol,address.disp,used))
    out.failed=true;
  return true;
}

static bool EmitLocalAddSubConst(CCodeOut &out,const CIntermediateCode *code,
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

static void EmitAssignResult(CCodeOut &out, const CIntermediateCode &node,
                             const CIntermediateCode &target, bool frame)
{
  auto store = [&](CRawType type) {
    if (target.local_reg)
      out.LocalStore(target.local_reg);
    else if (frame)
      out.Memory(CMemOp::Store, type, 5, 16, 0, target.address.disp);
    else
      out.Store(type);
  };
  store(target.type);
  if (node.type != target.type) {
    // The result conversion reads and writes a full word in the reused slot.
    if (!target.local_reg && TypeSize(target.type) < 8) {
      if (frame)
        out.Memory(CMemOp::Load, RT_I64, 5, 16, 0, target.address.disp);
      else
        out.Bytes(0x48, 0x8B, 0x02); // MOV RAX,[RDX]
    }
    out.Convert(target.type, node.type);
    store(RT_I64);
  }
}

static void StackScratch(CCodeOut &out,bool load,unsigned slot)
{
  const bool short_disp=slot<16;
  out.Bytes(0x48,load?0x8B:0x89,short_disp?0x4C:0x8C,0x24);
  out.Immediate(8*slot,short_disp?1:4); // MOV RCX,[RSP+disp] or its inverse.
}

static void MoveUserPush(CCodeOut &out,unsigned pending)
{
  if (!pending)
    return;
  // Move the new word above the expression spills and call setup words.
  out.Bytes(0x51,0x52); // PUSH RCX; PUSH RDX
  out.Memory(CMemOp::Load,RT_I64,4,16,0,16,2);
  for (unsigned i=2;i<2+pending;i++) {
    StackScratch(out,true,i+1);
    StackScratch(out,false,i);
  }
  out.LocalMove(1,2);
  StackScratch(out,false,2+pending);
  out.Bytes(0x5A,0x59); // POP RDX; POP RCX
}

static void EmitUserPop(CCodeOut &out,unsigned pending)
{
  if (!pending) {
    out.Bytes(0x58); // POP RAX
    return;
  }
  out.Bytes(0x51); // Preserve RCX without changing flags.
  out.Memory(CMemOp::Load,RT_I64,4,16,0,8*(pending+1));
  for (unsigned i=pending;i>0;i--) {
    StackScratch(out,true,i);
    StackScratch(out,false,i+1);
  }
  out.Bytes(0x59); // POP RCX
  out.Bytes(0x48,0x8D,0x64,0x24,0x08); // LEA RSP,[RSP+8]
}

static bool EmitAddress(CCodeOut &out,const CIntermediateCode *code,
                        const CIntermediateCode &target,CMemOp op,
                        unsigned depth,unsigned stack_slots,uint8_t group)
{
  CCodeOut::CSourceLine line(out,target.line_num);
  CDirectAddress direct;
  if (DirectAddress(code,target,direct)) {
    out.Memory(op,op==CMemOp::Lea?RT_I64:target.type,
               direct.base,direct.index,direct.shift,direct.disp,group);
    return !out.failed;
  }
  const auto &addr=target.address;
  if (!addr.valid) {
    if (!Emit(out,code,target.left,depth,stack_slots)) return false;
    if (op==CMemOp::Load)
      out.Load(target.type);
    else if (op==CMemOp::FltLoad || op==CMemOp::CmpImm8 ||
             op==CMemOp::CmpImmFull || op==CMemOp::IncDec)
      out.Memory(op,target.type,0,16,0,0,group);
    return !out.failed;
  }
  uint8_t base=5,index=16;
  if (addr.base!=NO_IC) {
    if (!Emit(out,code,addr.base,depth,stack_slots)) return false;
    base=0;
  }
  if (addr.index!=NO_IC && TypeSize(code[addr.index].type)==8)
    if (const auto reg=ICLocalReg(code[addr.index]))
      index=reg;
  if (addr.index!=NO_IC && index==16) {
    if (base==0) out.Bytes(0x50); // Preserve base across index evaluation.
    if (!Emit(out,code,addr.index,depth,stack_slots+(base==0))) return false;
    if (base==0) {
      out.Bytes(0x5A); // POP RDX
      base=2;
    }
    index=0;
  }
  out.Memory(op,op==CMemOp::Lea?RT_I64:target.type,base,index,
             addr.shift,addr.disp,group);
  return !out.failed;
}

static bool UnitIncDec(const CIntermediateCode &node)
{
  return IC__PP<=node.code && node.code<=IC_MM_ &&
         node.data==1 && !node.locked && IsInt(node.type);
}

static bool EmitUnitIncDec(CCodeOut &out,const CIntermediateCode *code,
                           const CIntermediateCode &node,unsigned depth,
                           unsigned slots,bool result)
{
  CCodeOut::CSourceLine line(out,node.line_num);
  const auto &target=code[node.left];
  const bool postfix=node.code==IC_PP_ || node.code==IC_MM_;
  const bool dec=node.code==IC__MM || node.code==IC_MM_;
  const bool read_old=result && postfix;
  const bool read_new=result && !postfix;

  // ICPreIncDec and ICPostIncDec update the operand and preserve CF.
  if (const auto reg=target.local_reg) {
    if (read_old) out.LocalLoad(reg);
    out.Bytes(0x48|(reg>=8?1:0),0xFF,0xC0|(dec?8:0)|(reg&7));
    if (read_new) out.LocalLoad(reg);
    return !out.failed;
  }

  const auto &address=code[target.left];
  const auto &mem=target.address;
  uint8_t base=5;
  int32_t disp=0;
  if (FrameAddress(mem))
    disp=mem.disp;
  else if (!mem.valid && address.code==IC_RBP)
    disp=int32_t(address.data);
  else {
    if (!result)
      return EmitAddress(out,code,target,CMemOp::IncDec,depth,slots,dec);
    if (!EmitAddress(out,code,target,CMemOp::Lea,depth,slots))
      return false;
    base=0;
    if (read_old) {
      base=1;
      out.LocalMove(base,0); // Preserve the address while loading the result.
    }
  }
  if (read_old) out.Memory(CMemOp::Load,target.type,base,16,0,disp);
  out.Memory(CMemOp::IncDec,target.type,base,16,0,disp,dec);
  if (read_new) out.Memory(CMemOp::Load,target.type,base,16,0,disp);
  return !out.failed;
}

static bool IsFloatUpdate(CICode op)
{
  return op==IC_ADD_EQU || op==IC_SUB_EQU || op==IC_MUL_EQU || op==IC_DIV_EQU;
}

static bool EmitFloatUpdate(CCodeOut &out,const CIntermediateCode *code,
                            const CIntermediateCode &node,bool used,
                            unsigned depth,unsigned slots)
{
  const auto op=ICCompoundOp(node.code);
  const auto &target=code[node.left];
  const auto &mem=target.address;
  const auto &addr=code[mem.valid && mem.base!=NO_IC ? mem.base : target.left];
  const auto reg=target.local_reg;
  const bool frame=FrameAddress(mem);
  const bool indexed=mem.index!=NO_IC &&
      (code[mem.index].code!=IC_IMM_I64 || code[mem.index].data);
  const bool displaced=mem.valid && (mem.disp || indexed);
  const bool late_ptr=!reg && !frame && !displaced && addr.code==IC_DEREF &&
      (addr.local_reg || FrameAddress(addr.address));
  const bool saved_addr=!reg && !frame && !late_ptr;
  if (saved_addr) {
    if (!EmitAddress(out,code,target,CMemOp::Lea,depth+1,slots))
      return false;
    out.Bytes(0x50); // PUSH RAX
    ++slots;
  }

  if (!EmitFloat(out,code,node.right,depth+1,slots))
    return false;

  const uint8_t base=frame?5:2;
  const int32_t disp=frame?mem.disp:0;
  if (saved_addr)
    out.Bytes(0x5A); // POP RDX
  else if (late_ptr) {
    // The reference reads a simple pointer after the right operand.
    out.Bytes(0x50);
    if (!EmitAddress(out,code,target,CMemOp::Lea,depth+1,slots+1))
      return false;
    out.Bytes(0x48,0x89,0xC2,0x58); // MOV RDX,RAX / POP RAX
  }

  if (reg) {
    out.LocalLoad(reg);
    out.Bytes(0x50);
    ICFOpEqu(out,op,4,0);
    out.Bytes(0x58);
    EmitAssignResult(out,node,target,false);
  } else if (node.type!=RT_F64) {
    ICFOpEqu(out,op,base,disp,true);
    EmitAssignResult(out,node,target,frame);
  } else {
    ICFOpEqu(out,op,base,disp);
    // ICFOpEqu reloads a by-value destination for a used result. Its
    // indirect form leaves the previous accumulator value as the result.
    if (used && (frame || displaced || addr.code==IC_RBP || addr.code==IC_DATA_ADDR ||
                 addr.code==IC_GLBL_ADDR || addr.code==IC_IMM_I64))
      out.Memory(CMemOp::Load,RT_F64,base,16,0,disp);
  }
  return !out.failed;
}

static bool EmitBitOp(CCodeOut &out, const CIntermediateCode *code,
                      const CIntermediateCode &node, unsigned depth,
                      unsigned stack_slots, bool used)
{
  const auto &bit = code[node.right];
  bool immediate = bit.code == IC_IMM_I64 && int64_t(bit.data) < 64;
  if (!immediate) {
    if (!Emit(out, code, node.right, depth + 1, stack_slots))
      return false;
    out.Bytes(0x50);
  }
  if (!Emit(out, code, node.left, depth + 1, stack_slots + !immediate))
    return false;
  if (!immediate)
    out.Bytes(0x59); // POP RCX
  ICBitOps(out, node.code, immediate, bit.data, used);
  return true;
}

static bool Emit(CCodeOut &out, const CIntermediateCode *code, uint32_t index,
                 unsigned depth, unsigned stack_slots)
{
  // The parser has a fixed nesting limit. A flat expression can still have
  // a deeper tree on the left than it did on the operator stack.
  if (depth >= 512)
    return false;
  const auto &node = code[index];
  CCodeOut::CSourceLine line(out,node.line_num);
  auto op = node.code;
  if (op==IC_F64_IDENTITY)
    return Emit(out,code,node.left,depth+1,stack_slots);
  if (op==IC_F64_PROMOTE || FloatOp(node))
    return EmitValue(out,code,index,depth,stack_slots,RT_F64);
  if (op==IC_TO_I64)
    return EmitValue(out,code,node.left,depth+1,stack_slots,RT_I64,
                     node.to_i64_call?CValueUse::ToI64:CValueUse::Convert);
  if ((op==IC_ADD_CONST || op==IC_SUB_CONST) && node.address.valid) {
    const auto &addr=node.address;
    out.Memory(CMemOp::Lea,RT_I64,code[addr.base].local_reg,16,0,addr.disp);
    return !out.failed;
  }
  if (op == IC_GET_RFLAGS) {
    out.Bytes(0x9C, 0x58); // PUSHFQ; POP RAX
    return true;
  }
  if (op==IC_CARRY) {
    out.Bytes(0x0F,0x92,0xC0,0x83,0xE0,0x01); // SETC AL; AND EAX,1
    return true;
  }
  if (op==IC_GET_RAX) return true;
  if (op == IC_RIP) {
    out.RipAddress();
    return !out.failed;
  }
  if (op==IC_POP) {
    EmitUserPop(out,stack_slots-out.stack_base);
    return true;
  }
  if (op==IC_PUSH || op==IC_SET_RFLAGS) {
    if (!EmitArg(out,code,node.left,depth+1,stack_slots,RT_I64))
      return false;
    if (op==IC_PUSH)
      MoveUserPush(out,stack_slots-out.stack_base);
    else
      out.Bytes(0x9D); // POPFQ
    return !out.failed;
  }
  if (op==IC_SET_RAX || op==IC_SET_RBP || op==IC_SET_RSP ||
      op==IC_CLFLUSH || op==IC_INVLPG) {
    if (!Emit(out,code,node.left,depth+1,stack_slots)) return false;
    out.Convert(code[node.left].type,RT_I64);
    switch (op) {
      case IC_SET_RBP:    out.Bytes(0x48,0x89,0xC5); break; // MOV RBP,RAX
      case IC_SET_RSP:    out.Bytes(0x48,0x89,0xC4); break; // MOV RSP,RAX
      case IC_CLFLUSH:    out.Bytes(0x0F,0xAE,0x38); break; // CLFLUSH [RAX]
      case IC_INVLPG:     out.Bytes(0x0F,0x01,0x38); break; // INVLPG [RAX]
      default: break; // SetRAX leaves the operand in RAX.
    }
    return !out.failed;
  }
  if (op==IC_GET_RBP || op==IC_GET_RSP) {
    out.Bytes(0x48,0x89,op==IC_GET_RBP?0xE8:0xE0); // MOV RAX,RBP or RSP
    return true;
  }
  if (op==IC_RDTSC)
    return ICCopyTemplate(out,CMP_TEMPLATE_RDTSC);
  if (op>=IC_IN_U8 && op<=IC_IN_U32) {
    const auto &port=code[node.left];
    bool immediate=port.code==IC_IMM_I64 && int64_t(port.data)<=255;
    if (!immediate && !Emit(out,code,node.left,depth+1,stack_slots))
      return false;
    ICPort(out,op,immediate,port.data);
    return true;
  }
  if (op>=IC_OUT_U8 && op<=IC_OUT_U32) {
    const auto &port=code[node.left];
    bool immediate=port.code==IC_IMM_I64 && int64_t(port.data)<=255;
    if (!Emit(out,code,node.right,depth+1,stack_slots)) return false;
    if (!immediate) {
      out.Bytes(0x50); // Preserve value across port evaluation.
      if (!Emit(out,code,node.left,depth+1,stack_slots+1)) return false;
      out.Bytes(0x48,0x89,0xC2,0x58); // MOV RDX,RAX / POP RAX
    }
    ICPort(out,op,immediate,port.data);
    return true;
  }
  if (op>=IC_BT && op<=IC_LBTC)
    return EmitBitOp(out,code,node,depth,stack_slots,true);
  if ((op>=IC_SWAP_U8 && op<=IC_SWAP_I64) || op==IC_MOD_U64) {
    if (const auto left=ICLocalReg(code[node.left]); left && op!=IC_MOD_U64) {
      const auto right=ICLocalReg(code[node.right]);
      if (!right && !Emit(out,code,node.right,depth+1,stack_slots))
        return false;
      ICSwap(out,op,left,right);
      return !out.failed;
    }
    if (!Emit(out,code,node.right,depth+1,stack_slots)) return false;
    out.Bytes(0x50);
    if (!Emit(out,code,node.left,depth+1,stack_slots+1)) return false;
    out.Bytes(0x59); // POP RCX
    if (op==IC_MOD_U64) ICModU64(out);
    else ICSwap(out,op,0,1);
    return !out.failed;
  }
  if (op == IC_FS || op == IC_GS) {
    out.Bytes(op == IC_FS ? 0x64 : 0x65, 0x48, 0x8B, 0x04, 0x25);
    out.Immediate(0, 4);
    return true;
  }
  if (op == IC_QUE_INS || op == IC_QUE_INS_REV) {
    if (!Emit(out, code, node.right, depth + 1, stack_slots))
      return false;
    out.Bytes(0x50); // PUSH predecessor or successor
    if (!Emit(out, code, node.left, depth + 1, stack_slots + 1))
      return false;
    out.Bytes(0x59); // POP RCX
    if (op == IC_QUE_INS) {
      out.Bytes(0x48,0x8B,0x11);      // MOV RDX,[RCX]
      out.Bytes(0x48,0x89,0x01);      // MOV [RCX],RAX
      out.Bytes(0x48,0x89,0x10);      // MOV [RAX],RDX
      out.Bytes(0x48,0x89,0x48,0x08); // MOV [RAX+8],RCX
      out.Bytes(0x48,0x89,0x42,0x08); // MOV [RDX+8],RAX
    } else {
      out.Bytes(0x48,0x8B,0x51,0x08); // MOV RDX,[RCX+8]
      out.Bytes(0x48,0x89,0x02);      // MOV [RDX],RAX
      out.Bytes(0x48,0x89,0x08);      // MOV [RAX],RCX
      out.Bytes(0x48,0x89,0x50,0x08); // MOV [RAX+8],RDX
      out.Bytes(0x48,0x89,0x41,0x08); // MOV [RCX+8],RAX
    }
    return true;
  }
  if (op>=IC_MIN_I64 && op<=IC_MAX_U64) {
    if (!Emit(out, code, node.right, depth + 1, stack_slots))
      return false;
    out.Convert(code[node.right].type, RT_I64);
    out.Bytes(0x50); // PUSH RAX
    if (!Emit(out, code, node.left, depth + 1, stack_slots + 1))
      return false;
    out.Convert(code[node.left].type, RT_I64);
    ICMinMax(out,op);
    return true;
  }
  if (op == IC_ADDR) {
    const auto &fun = *reinterpret_cast<const CHashFun *>(node.data);
    bool indirect = !out.AOT() && (fun.cls.flags & CF_EXTERN);
    FunAddress(out, fun, indirect);
    if (indirect)
      out.Load(RT_I64);
    return true;
  }
  if (op == IC_GET_LABEL) {
    out.Bytes(0x48, 0x8D, 0x05); // LEA RAX,[RIP+label]
    out.Immediate(0, 4);
    out.PatchBranch(out.size, code[node.right].data);
    return true;
  }
  if (op == IC_CALL || op == IC_CALL_INDIRECT || op == IC_CALL_TRY) {
    bool spilled=out.SpillR9();
    stack_slots+=spilled;
    auto *fun = reinterpret_cast<CHashFun *>(node.data);
    uint32_t slots = node.right, arg = node.left;
    bool indirect_call = op == IC_CALL_INDIRECT;
    // SysTryHC aligns its own C++ call and saves the unpadded guest stack.
    bool pad =
        op != IC_CALL_TRY && !((stack_slots + slots + indirect_call) & 1);
    if (pad)
      out.StackAdjust(-8);
    if (indirect_call) {
      if (!Emit(out, code, node.call_target, depth + 1, stack_slots + pad))
        return false;
      out.Bytes(0x50); // Keep the target below the arguments.
    }
    // Arguments are evaluated and pushed from right to left.
    for (uint32_t pushed = 0; pushed < slots; ++pushed) {
      const auto &push = code[arg];
      if (!EmitArg(out,code,push.left,depth+1,
                   stack_slots+pad+indirect_call+pushed,push.type))
        return false;
      arg = push.right;
    }
    if (indirect_call) {
      const auto disp=8*slots;
      out.Bytes(0xFF,disp<=INT8_MAX?0x54:0x94,0x24); // CALL [RSP+disp]
      out.Immediate(disp,disp<=INT8_MAX?1:4);
    } else
      FunCall(out,*fun);
    uint32_t drop = pad + indirect_call + (FunPopsArgs(*fun) ? 0 : slots);
    if (drop)
      out.StackAdjust(8 * drop);
    out.RestoreR9(spilled);
    return true;
  }
  if (op == IC_RBP) {
    out.Bytes(0x48, 0x8D, 0x85); // LEA RAX,[RBP+disp32]
    out.Immediate(node.data, 4);
    return true;
  }
  if (op == IC_ASSIGN || ICIsCompoundAssign(op)) {
    if (EmitLocalRegAssign(out,code,node,true) ||
        EmitMemImmediateAssign(out,code,node,true) ||
        EmitRaxAssign(out,code,node,true) ||
        EmitLocalAddSubConst(out,code,node,true,depth,stack_slots))
      return !out.failed;
    const auto &target = code[node.left];
    const auto &rhs=code[node.right];
    const bool convert_bitwise=ICIsBitwiseAssign(op) &&
                               code[ICF64Value(code,node.right)].code==IC_F64_PROMOTE;
    const auto use=op==IC_ASSIGN || convert_bitwise ?
        CValueUse::Convert : CValueUse::Value;
    const auto right=op==IC_ASSIGN ? target.type : convert_bitwise ? RT_I64 : rhs.type;
    if (node.locked) {
      if (target.local_reg ||
          !EmitAddress(out,code,target,CMemOp::Lea,depth+1,stack_slots))
        return false;
      out.Bytes(0x50); // Save the lvalue across RHS evaluation.
      if (!EmitValue(out,code,node.right,depth+1,stack_slots+1,
                     convert_bitwise?RT_I64:target.type,use))
        return false;
      out.Bytes(0x5A); // POP RDX
      return ICLockedUpdate(out,op,target.type,false);
    }
    if (target.type==RT_F64 && IsFloatUpdate(op))
      return EmitFloatUpdate(out,code,node,true,depth,stack_slots);
    if (target.local_reg) {
      if (!EmitValue(out,code,node.right,depth+1,stack_slots,right,use))
        return false;
      if (op!=IC_ASSIGN)
        ICCompoundAssign(out,node,rhs,target.type,right,true,
                         stack_slots,target.local_reg);
      EmitAssignResult(out,node,target,false);
      return true;
    }
    bool frame=FrameAddress(target.address);
    if (!frame) {
      const auto &address=code[target.left];
      if (op==IC_ASSIGN && !target.address.valid && !address.locked &&
          (address.code==IC_PP_ || address.code==IC_MM_)) {
        const auto &pointer=code[address.left];
        const bool inc=address.code==IC_PP_;
        if (!EmitValue(out,code,node.right,depth+1,stack_slots,target.type,use))
          return false;
        out.Bytes(0x50); // Save the RHS while locating the pointer.
        if (pointer.local_reg) {
          out.LocalLoad(pointer.local_reg);
        } else {
          if (!EmitAddress(out,code,pointer,CMemOp::Lea,depth+1,stack_slots+1))
            return false;
          out.Bytes(0x48,0x89,0xC1); // MOV RCX,RAX
          out.Load(pointer.type);
        }
        out.Bytes(0x48,0x89,0xC2,0x58); // MOV RDX,RAX and POP RAX
        out.Extend(target.type,0xC0);
        EmitAssignResult(out,node,target,false);
        // ICAssignPostIncDec in BackB.HC updates the pointer after the store.
        if (!pointer.local_reg && address.data==1 && TypeSize(pointer.type)==8) {
          out.Bytes(0x48,0xFF,inc?0x01:0x09); // INC or DEC QWORD [RCX]
        } else {
          out.Bytes(0x50,0x48,0x89,0xD0); // PUSH RAX and MOV RAX,RDX
          out.AddSub(inc,address.data);
          if (pointer.local_reg) {
            out.LocalStore(pointer.local_reg);
          } else {
            out.Bytes(0x48,0x89,0xCA); // MOV RDX,RCX
            out.Store(pointer.type);
          }
          out.Bytes(0x58); // POP RAX
        }
        return true;
      }
      const bool local_pointer=address.code==IC_DEREF &&
          (address.local_reg || FrameAddress(address.address));
      const auto &mem=target.address;
      unsigned rhs_budget=128;
      if (op==IC_ASSIGN && local_pointer &&
          (!mem.valid || (mem.base==target.left && mem.index==NO_IC)) &&
          !OptStableStoreValue(code,node.right,rhs_budget)) {
        if (!EmitValue(out,code,node.right,depth+1,stack_slots,target.type,use))
          return false;
        // Read the destination pointer after evaluating the value.
        if (address.local_reg && TypeSize(address.type)==8 &&
            (!mem.valid || !mem.disp)) {
          out.LocalMove(2,address.local_reg); // MOV RDX,local
        } else {
          out.Bytes(0x50); // PUSH RAX
          if (!EmitAddress(out,code,target,CMemOp::Lea,depth+1,stack_slots+1))
            return false;
          out.Bytes(0x48,0x89,0xC2,0x58); // MOV RDX,RAX and POP RAX
        }
        out.Extend(target.type,0xC0);
        EmitAssignResult(out,node,target,false);
        return true;
      }
      if (!target.address.valid && address.code==IC_RBP) {
        // Preserve the incoming accumulator and the stack slot for the address.
        out.Bytes(0x48,0x8D,0x95); // LEA RDX,[RBP+disp32]
        out.Immediate(address.data,4);
        out.Bytes(0x52); // PUSH RDX
      } else {
        if (!EmitAddress(out,code,target,CMemOp::Lea,depth+1,stack_slots))
          return false;
        out.Bytes(0x50); // PUSH RAX
      }
    }
    if (!EmitValue(out,code,node.right,depth+1,stack_slots+!frame,right,use))
      return false;
    if (op == IC_ASSIGN) {
      out.Extend(target.type, 0xC0);
    } else {
      auto mode=code[target.left].code;
      ICCompoundAssign(out, node, rhs, target.type,right,
                       mode==IC_IMM_I64 || mode==IC_DATA_ADDR ||
                           mode==IC_GLBL_ADDR || mode==IC_RBP,
                       stack_slots+!frame,0,frame?&target.address:nullptr);
    }
    if (!frame)
      out.Bytes(0x5A); // POP RDX
    EmitAssignResult(out,node,target,frame);
    return true;
  }
  if (op == IC_STR_CONST) {
    out.StringAddress(node.right);
    return true;
  }
  if (op == IC_ASM_ADDR) {
    if (!out.AOT())
      return false;
    out.RelAddress(reinterpret_cast<const void *>(node.data));
    return true;
  }
  if (op == IC_GLBL_ADDR) {
    auto *var = reinterpret_cast<CHashGlblVar *>(node.data);
    if (out.AOT()) {
      if (var->flags & GVF_DATA_HEAP)
        out.HeapGlblAddress(*var->heap_glbl);
      else if (var->sym.hash.type & HTF_IMPORT)
        out.ImportAddress(var->sym);
      else
        out.RelAddress(var->flags & GVF_ALIAS
                           ? static_cast<const void *>(var->data_addr)
                           : static_cast<const void *>(var),
                       var->sym.import_name);
    } else if (var->flags & GVF_EXTERN) {
      out.MoveRAX(reinterpret_cast<uintptr_t>(&var->data_addr));
      out.Load(RT_I64);
    } else
      out.MoveRAX(reinterpret_cast<uintptr_t>(var->data_addr));
    return true;
  }
  if (op == IC_DATA_ADDR) {
    if (out.AOT())
      out.RelAddress(reinterpret_cast<const void *>(node.data));
    else
      out.MoveRAX(node.data);
    return true;
  }
  if (ICIsAsmAddr(op))
    return ICLoadAsmAddr(out,node);
  if (op == IC_IMM_I64 || op == IC_IMM_F64) {
    out.MoveRAX(node.data);
    return true;
  }
  if (IC__PP <= op && op <= IC_MM_) {
    if (!node.data) // BackA.HC::ICAddSubEctImm omits zero updates.
      return Emit(out,code,node.left,depth+1,stack_slots);
    if (UnitIncDec(node))
      return EmitUnitIncDec(out,code,node,depth+1,stack_slots,true);
    const auto &target = code[node.left];
    const bool postfix = op == IC_PP_ || op == IC_MM_;
    const bool inc = op == IC__PP || op == IC_PP_;
    if (node.locked) {
      if (target.local_reg ||
          !EmitAddress(out,code,target,CMemOp::Lea,depth+1,stack_slots))
        return false;
      out.Bytes(0x48,0x89,0xC2); // MOV RDX,RAX
      out.MoveRAX(node.data);
      return ICLockedUpdate(out,inc?IC_ADD_EQU:IC_SUB_EQU,target.type,postfix);
    }
    if (target.local_reg) {
      out.LocalLoad(target.local_reg);
      if (postfix)
        out.Bytes(0x48,0x89,0xC1); // MOV RCX,RAX
      out.AddSub(inc,node.data);
      out.LocalStore(target.local_reg);
      if (postfix)
        out.Bytes(0x48,0x89,0xC8); // MOV RAX,RCX
      return true;
    }
    bool frame=FrameAddress(target.address);
    if (frame)
      out.Memory(CMemOp::Load,target.type,5,16,0,target.address.disp);
    else {
      if (!EmitAddress(out,code,target,CMemOp::Lea,depth+1,stack_slots))
        return false;
      out.Bytes(0x50); // Save the address for the store.
      out.Load(target.type);
    }
    if (postfix)
      out.Bytes(0x50);
    if (target.type == RT_F64) {
      ICCopyTemplate(out,inc?CMP_TEMPLATE_INC:CMP_TEMPLATE_DEC);
    } else {
      out.AddSub(inc,node.data);
      out.Extend(target.type, 0xC0);
    }
    if (postfix)
      out.Bytes(0x59); // POP RCX
    if (frame)
      out.Memory(CMemOp::Store,target.type,5,16,0,target.address.disp);
    else {
      out.Bytes(0x5A); // POP RDX
      out.Store(target.type);
    }
    if (postfix)
      out.Bytes(0x48, 0x89, 0xC8); // MOV RAX,RCX
    return true;
  }
  if (op==IC_DEREF && node.local_reg) {
    out.LocalLoad(node.local_reg);
    return true;
  }
  if (op==IC_DEREF && node.address.valid)
    return EmitAddress(out,code,node,CMemOp::Load,depth+1,stack_slots);
  if (node.cmp_f64_zero) {
    const bool reversed=code[node.left].code!=IC_DEREF;
    if (!Emit(out,code,reversed?node.right:node.left,depth+1,stack_slots))
      return false;
    const auto comparison=reversed?(op==IC_LESS?IC_GREATER:IC_LESS_EQU):op;
    out.Test();
    out.SetBool(CmpCondition(comparison,false));
    return true;
  }
  if ((op==IC_ADD || op==IC_SUB) && !out.r9_live &&
      ICIsAsmAddr(code[node.left].code) && ICIsAsmAddr(code[node.right].code)) {
    ICBinaryAsmAddr(out,op,code[node.left],code[node.right]);
    return true;
  }
  if (op==IC_SUB && code[node.left].code==IC_IMM_I64 &&
      IsInt(code[node.right].type)) {
    if (!Emit(out,code,node.right,depth+1,stack_slots))
      return false;
    out.LocalMove(1,0);
    out.MoveImmediate(0,code[node.left].data);
    IntBinary(out,op,false);
    return true;
  }
  if (!Emit(out, code, node.left, depth + 1, stack_slots))
    return false;
  auto left = code[node.left].type;
  if (op == IC_QUE_INIT) {
    out.Bytes(0x48,0x89,0x00);      // MOV [RAX],RAX
    out.Bytes(0x48,0x89,0x40,0x08); // MOV [RAX+8],RAX
    return true;
  }
  if (op == IC_QUE_REM) {
    out.Bytes(0x48,0x8B,0x08);      // MOV RCX,[RAX]
    out.Bytes(0x48,0x8B,0x50,0x08); // MOV RDX,[RAX+8]
    out.Bytes(0x48,0x89,0x0A);      // MOV [RDX],RCX
    out.Bytes(0x48,0x89,0x51,0x08); // MOV [RCX+8],RDX
    return true;
  }
  if (ICUnary(out,op,left) || ICFTemplateFun(out,op,left))
    return true;
  if (op == IC_DEREF) {
    if (!TypeSize(node.type))
      return false;
    out.Load(node.type);
    return true;
  }
  if (op == IC_HOLYC_TYPECAST) {
    if (code[node.left].code == IC_DEREF)
      out.Extend(node.type, 0xC0);
    return true;
  }
  if (op == IC_TO_F64) {
    out.Convert(left, RT_F64);
    return true;
  }
  if (op == IC_NOT) {
    out.Test();
    out.SetBool(4);
    return true;
  }
  if (op == IC_COM || op == IC_UNARY_MINUS) {
    if (op == IC_UNARY_MINUS && left == RT_F64)
      out.Bytes(0x48, 0x0F, 0xBA, 0xF8, 63); // BTC RAX,63
    else
      out.Bytes(0x48, 0xF7, op == IC_COM ? 0xD0 : 0xD8);
    return true;
  }
  if (op == IC_ADD_CONST || op == IC_SUB_CONST) {
    out.AddSub(op==IC_ADD_CONST,node.data);
    return true;
  }
  if (op == IC_AND && node.right == NO_IC) {
    if (node.data<=INT32_MAX) {
      out.Instruction(ICBinaryRhs(op,{COptRhsKind::Imm32,int32_t(node.data),0}));
    } else {
      bool wide=node.data>UINT32_MAX;
      if (wide)
        out.Bytes(0x48);
      out.Bytes(0xB9); // MOV ECX,imm32 or MOV RCX,imm64
      out.Immediate(node.data,wide?8:4);
      out.Bytes(0x48,0x23,0xC1); // AND RAX,RCX
    }
    return true;
  }
  if (op == IC_SHL_CONST || op == IC_SHR_CONST) {
    bool uns=IsUnsigned(node.type);
    uint8_t modrm=op==IC_SHL_CONST?0xE0:uns?0xE8:0xF8;
    if (node.data==1)
      out.Bytes(0x48,0xD1,modrm);
    else
      out.Bytes(0x48,0xC1,modrm,node.data);
    return true;
  }
  if (node.rhs.kind!=COptRhsKind::Stack) {
    if (op==IC_DIV || op==IC_MOD || op==IC_SHL || op==IC_SHR) {
      // ICDiv, ICMod and ICShift load their second operand into RCX.
      const auto &rhs=node.rhs;
      if (rhs.kind==COptRhsKind::Imm32) {
        if (rhs.disp<0)
          out.Bytes(0x48,0xC7,0xC1); // MOV RCX,sign-extended imm32
        else
          out.Bytes(0xB9); // MOV ECX,imm32
        out.Immediate(uint32_t(rhs.disp),4);
      } else if (rhs.kind==COptRhsKind::Reg)
        out.LocalMove(1,rhs.reg);
      else
        out.Memory(CMemOp::Load,RT_I64,rhs.reg,rhs.index,rhs.shift,rhs.disp,1);
      IntBinary(out,op,IsUnsigned(node.type));
      return true;
    }
    auto ins=ICBinaryRhs(op,node.rhs);
    if (ins.count) {
      out.Instruction(ins);
      if (ICIsComparison(op))
        out.SetBool(CmpCondition(op,node.cmp_unsigned || IsUnsigned(left) ||
                                  IsUnsigned(code[node.right].type)));
      return true;
    }
  }
  // A value expression evaluates both operands. Branch lowering belongs to
  // the statement compiler.
  bool logical = op == IC_AND_AND || op == IC_OR_OR || op == IC_XOR_XOR;
  if (logical) {
    out.Test();
    out.SetBool(5);
  }
  bool use_r9=node.stack_reg && !out.r9_live;
  if (node.chain) {
    out.Bytes(0x50); // Keep the preceding comparison's result.
    out.Bytes(0x51); // Reuse the preceding comparison's right operand.
    left = code[code[node.left].right].type;
  } else if (use_r9) {
    out.Bytes(0x49,0x89,0xC1); // MOV R9,RAX
    out.r9_live=true;
  } else
    out.Bytes(0x50);
  if (!Emit(out, code, node.right, depth + 1,
            stack_slots + (node.chain ? 2 : use_r9 ? 0 : 1)))
    return false;
  if (logical) {
    out.Test();
    out.SetBool(5);
  }
  auto right = code[node.right].type;
  if (node.asm_distance && IsInt(left) && IsInt(right) &&
      ICAsmDistanceResult(out,op,use_r9))
    return true;
  ICBinaryOperands(out,use_r9);
  if (!logical && (left == RT_F64 || right == RT_F64 || op == IC_POWER))
    FltBinary(out, node, left, right, stack_slots);
  else if (op==IC_DIV || op==IC_MOD || op==IC_SHR)
    IntBinary(out, op, IsUnsigned(node.type));
  else
    IntBinary(out, op, node.cmp_unsigned || IsUnsigned(left) || IsUnsigned(right));
  if (node.chain)
    out.Bytes(0x5A, 0x48, 0x21, 0xD0); // POP RDX / AND RAX,RDX
  return true;
}

static bool CompareImm32(const CIntermediateCode &node)
{
  return node.code==IC_IMM_I64 &&
         node.data==uint64_t(int64_t(int32_t(node.data)));
}

static CICode ReverseComparison(CICode op)
{
  switch (op) {
    case IC_LESS: return IC_GREATER;
    case IC_GREATER: return IC_LESS;
    case IC_GREATER_EQU: return IC_LESS_EQU;
    case IC_LESS_EQU: return IC_GREATER_EQU;
    default: return op;
  }
}

static bool EmitCompareImmBranch(CCodeOut &out,const CIntermediateCode *code,
                                 const CIntermediateCode &cmp,CIntermediateCode &branch,
                                 bool swap,unsigned stack_slots)
{
  const auto value=swap?cmp.right:cmp.left;
  const auto &source=code[value],&literal=code[swap?cmp.left:cmp.right];
  const auto bits=int32_t(literal.data);
  const auto width=TypeSize(source.type);
  const auto op=swap?ReverseComparison(cmp.code):cmp.code;
  const bool short_imm=width==1 || (INT8_MIN<=bits && bits<=INT8_MAX);
  const auto mem_op=short_imm?CMemOp::CmpImm8:CMemOp::CmpImmFull;
  const unsigned imm_bytes=short_imm?1:width==2?2:4;
  CBranchMemory address;
  const bool direct=ICBranchMemory(out,code,source,address,imm_bytes);
  if (!source.local_reg && ForwardLoad(code,source)) {
    // ICCmpAndBranch compares a direct memory operand at its declared width.
    if (direct)
      ICBranchMemOp(out,mem_op,source.type,address,0,imm_bytes);
    else if (!EmitAddress(out,code,source,mem_op,0,stack_slots))
      return false;
    out.Immediate(literal.data,imm_bytes);
  } else {
    auto reg=ICLocalReg(source);
    if (!reg && !Emit(out,code,value,0,stack_slots))
      return false;
    out.Instruction(ICBinaryRhs(op,{COptRhsKind::Imm32,bits,0},reg));
  }
  const bool uns=cmp.cmp_unsigned || IsUnsigned(source.type) || IsUnsigned(literal.type);
  out.LabelConditionBranch(branch,CmpCondition(op,uns)^(branch.code==IC_BR_ZERO),
                           code[branch.right].data);
  return !out.failed;
}

static bool KeepFloatBranchRhs(const CIntermediateCode *code,const CIntermediateCode &rhs)
{
  if (rhs.type!=RT_F64)
    return false;
  constexpr uint64_t one=0x3FF0000000000000ULL;
  switch (rhs.code) {
  case IC_UNARY_MINUS: case IC_F64_PROMOTE:
    return true;
  case IC_TO_F64:
    return code[rhs.left].type!=RT_F64;
  case IC_MUL:
    if (code[rhs.left].code==IC_IMM_F64 && code[rhs.left].data==one)
      return false;
    [[fallthrough]];
  case IC_DIV:
    return code[rhs.right].code!=IC_IMM_F64 || code[rhs.right].data!=one;
  default:
    return FloatOp(rhs);
  }
}

static bool EmitComparisonChain(CCodeOut &out,const CIntermediateCode *code,
                                CIntermediateCode &branch,uint32_t *links,
                                unsigned count,unsigned stack_slots)
{
  auto left=ICF64Value(code,code[links[count-1]].left);
  auto left_type=code[left].type;
  auto left_reg=ICLocalReg(code[left]);
  if (!left_reg && !Emit(out,code,left,0,stack_slots))
    return false;
  const auto target=code[branch.right].data;
  const bool branch_on_false=branch.code==IC_BR_ZERO;
  for (unsigned i=count;i--;) {
    const auto &cmp=code[links[i]];
    const auto &rhs=code[ICF64Value(code,cmp.right)];
    const auto right_reg=ICLocalReg(rhs);
    CBranchMemory mem;
    const bool floating=left_type==RT_F64 || rhs.type==RT_F64;
    const bool relational=cmp.code>=IC_LESS;
    const bool float_order=floating && relational;
    const bool float_equality=floating && !relational && left_type!=rhs.type;
    uint8_t condition=CmpCondition(cmp.code,cmp.cmp_unsigned ||
                                  IsUnsigned(left_type) || IsUnsigned(rhs.type));
    if (!float_order && !float_equality && right_reg) {
      out.CompareRegisters(left_reg,right_reg);
      left_reg=right_reg;
    } else if (!i && !floating && cmp.rhs.kind!=COptRhsKind::Stack) {
      auto ins=ICBinaryRhs(cmp.code,cmp.rhs,left_reg);
      if (!ins.count)
        return false;
      out.Instruction(ins);
    } else if (!i && !floating && TypeSize(rhs.type)==8 &&
               ICBranchMemory(out,code,rhs,mem)) {
      // A final comparison does not need to preserve the RHS for a chain.
      CCodeOut::CSourceLine line(out,rhs.line_num);
      ICBranchMemOp(out,CMemOp::CmpRegMem,rhs.type,mem,left_reg);
    } else {
      // Snapshot the left value before evaluating an operand with side effects.
      if (left_reg)
        out.LocalMove(0,left_reg);
      if (float_order && KeepFloatBranchRhs(code,rhs)) {
        out.Bytes(0x50); // PUSH RAX
        const bool unary=rhs.code==IC_TO_F64 || rhs.code==IC_UNARY_MINUS;
        if (!EmitFloat(out,code,unary?rhs.left:cmp.right,0,stack_slots+1))
          return false;
        if (rhs.code==IC_UNARY_MINUS)
          out.Bytes(0xD9,0xE0); // FCHS
        FltBranchCompareX87(out,left_type,i!=0);
        condition=CmpCondition(cmp.code,true);
      } else {
        if (right_reg)
          out.LocalMove(1,right_reg);
        else {
          out.Bytes(0x50); // PUSH RAX
          if (!Emit(out,code,cmp.right,0,stack_slots+1))
            return false;
          out.LocalMove(1,0);
          out.Bytes(0x58); // POP RAX
        }
        if (float_order)
          condition=FltBranchCompare(out,cmp.code,left_type,rhs.type);
        else if (float_equality)
          FltEqualityFlags(out,left_type,rhs.type);
        else
          out.CompareRegisters(0,1);
        if (i)
          out.LocalMove(0,1);
      }
      left_reg=0;
    }

    left_type=rhs.type;
    if (i) {
      auto end=out.ConditionBranch(condition^1);
      if (end>INT32_MAX)
        return false;
      links[i]=static_cast<uint32_t>(end);
      if (branch_on_false)
        out.PatchBranch(end,target);
    } else
      out.LabelConditionBranch(branch,condition^branch_on_false,target);
  }
  if (!branch_on_false)
    for (unsigned i=1;i<count;i++)
      out.PatchBranch(links[i],out.size);
  return true;
}

static bool EmitConditionalBranch(CCodeOut &out,const CIntermediateCode *code,
                                  CIntermediateCode &branch,unsigned stack_slots)
{
  const auto &condition=code[branch.left];
  if (condition.chain) {
    uint32_t links[512];
    unsigned count=0;
    for (auto i=branch.left;count<512;i=code[i].left) {
      const auto &cmp=code[i];
      if (!ICIsComparison(cmp.code))
        break;
      links[count++]=i;
      if (!cmp.chain)
        return EmitComparisonChain(out,code,branch,links,count,stack_slots);
    }
  } else if (ICIsComparison(condition.code)) {
    const auto &left=code[condition.left],&right=code[condition.right];
    // OptBrZero and OptBrNotZero turn discarded comparisons into flag branches.
    const bool integer=IsInt(left.type) && IsInt(right.type);
    const bool swap=integer && CompareImm32(left);
    if (integer && (swap || CompareImm32(right)))
      return EmitCompareImmBranch(out,code,condition,branch,swap,stack_slots);
    if (integer && TypeSize(left.type)==8) {
      CBranchMemory lhs,rhs;
      const auto reg=ICLocalReg(right);
      const bool extend=TypeSize(right.type)<8 && ICBranchMemory(out,code,right,rhs);
      if ((reg || extend) && ICBranchMemory(out,code,left,lhs)) {
        // ICCmpAndBranch loads the narrow operand into RAX, then reads the left.
        if (extend) {
          CCodeOut::CSourceLine line(out,right.line_num);
          ICBranchMemOp(out,CMemOp::Load,right.type,rhs);
        }
        ICBranchMemOp(out,CMemOp::CmpMemReg,left.type,lhs,reg);
        const bool uns=condition.cmp_unsigned || IsUnsigned(left.type) || IsUnsigned(right.type);
        out.LabelConditionBranch(branch,CmpCondition(condition.code,uns)^(branch.code==IC_BR_ZERO),
                                 code[branch.right].data);
        return !out.failed;
      }
    }
    if (integer ||
        (condition.code>=IC_LESS && !condition.cmp_f64_zero &&
         KeepFloatBranchRhs(code,code[ICF64Value(code,condition.right)]))) {
      auto link=branch.left;
      return EmitComparisonChain(out,code,branch,&link,1,stack_slots);
    }
  }
  uint32_t operand;
  uint64_t mask;
  if (OptAndBranchImm(code,condition,operand,mask)) {
    if (ICSingleBit(mask)) {
      if (EmitBitTestBranch(out,code,code[operand],std::countr_zero(mask),branch))
        return !out.failed;
    } else {
      if (!Emit(out,code,operand,0,stack_slots))
        return false;
      out.TestImmediate(uint32_t(mask));
      out.LabelBranch(branch,branch.code,code[branch.right].data);
      return !out.failed;
    }
  }
  CBranchMemory mem;
  if (TypeSize(condition.type)==1 && ICBranchMemory(out,code,condition,mem,1)) {
    // ICTestAndBranch uses TEST byte [mem],0xFF without touching RAX.
    ICBranchMemOp(out,CMemOp::TestBit,condition.type,mem,0,1);
    out.Bytes(UINT8_MAX);
  } else if (const auto reg=ICLocalReg(condition); reg && TypeSize(condition.type)==8)
    out.Test(reg);
  else {
    if (!Emit(out,code,branch.left,0,stack_slots))
      return false;
    out.Test();
  }
  out.LabelBranch(branch,branch.code,code[branch.right].data);
  return true;
}

static bool EmitBody(CCodeOut &out, CCodeCtrl &coc, CRawType type,
                     unsigned stack_slots, bool function_body)
{
  auto *code = coc.code;
  const auto frame_slots=stack_slots;
  unsigned catch_depth=0;
  for (auto i = coc.first; i != NO_IC; i = code[i].next) {
    auto &node = code[i];
    CCodeOut::CSourceLine line(out,node.line_num);
    const auto &trace_node=out.Tracing() && node.left<coc.Count() && code[node.left].trace
        ? code[node.left] : node;
    CCodeOut::CTraceSpan trace(out,trace_node);
    out.stack_base=stack_slots;
    switch (node.code) {
    case IC_ASM:
      if (!out.Asm(*reinterpret_cast<CAsm *>(node.data)))
        return false;
      break;
    case IC_LABEL:
      out.RecordSourceLine();
      node.data = out.size;
      break;
    case IC_JMP:
      // A folded condition still leaves its value in RAX, as the original
      // conditional branch did.
      if (node.left!=NO_IC && !Emit(out,code,node.left,0,stack_slots))
        return false;
      [[fallthrough]];
    case IC_SUB_CALL:
      out.LabelBranch(node,node.code,code[node.right].data);
      break;
    case IC_SUB_ENTRY:
      out.RecordSourceLine();
      ++stack_slots;
      break;
    case IC_CATCH_ENTRY:
      out.RecordSourceLine();
      node.data = stack_slots;
      stack_slots = 1; // TestExcept enters the handler on its aligned stack.
      ++catch_depth;
      break;
    case IC_RET:
      if (node.right == NO_IC)
        --stack_slots;
      else {
        stack_slots = code[node.right].data;
        --catch_depth;
      }
      out.Bytes(0xC3);
      break;
    case IC_SWITCH:
    case IC_NOBOUND_SWITCH:
      if (!EmitValue(out,code,node.left,0,stack_slots,RT_I64))
        return false;
      out.Switch(*reinterpret_cast<const CSwitchTable *>(node.data), code,
                 node.code == IC_NOBOUND_SWITCH);
      break;
    case IC_BR_ZERO:
    case IC_BR_NOT_ZERO:
      if (!EmitConditionalBranch(out,code,node,stack_slots))
        return false;
      break;
    case IC_END_EXP:
      if (function_body && node.left != NO_IC) {
        const auto &expression=code[node.left];
        if (expression.code>=IC_BT && expression.code<=IC_LBTC) {
          CCodeOut::CSourceLine source(out,expression.line_num);
          if (!EmitBitOp(out,code,expression,0,stack_slots,false))
            return false;
          break;
        }
        if (UnitIncDec(expression)) {
          if (!EmitUnitIncDec(out,code,expression,1,stack_slots,false))
            return false;
          break;
        }
        if (expression.type==RT_F64 && !expression.locked && IsFloatUpdate(expression.code)) {
          const auto &target=code[expression.left];
          if (target.type==RT_F64 && !target.local_reg && FrameAddress(target.address)) {
            CCodeOut::CSourceLine source(out,expression.line_num);
            if (!EmitFloatUpdate(out,code,expression,false,1,stack_slots))
              return false;
            break;
          }
        }
        if (EmitLocalRegAssign(out,code,expression,false) ||
            EmitDirectMemAssign(out,code,expression) ||
            EmitMemImmediateAssign(out,code,expression,false) ||
            EmitRaxAssign(out,code,expression,false) ||
            EmitLocalAddSubConst(out,code,expression,false,1,stack_slots)) {
          if (out.failed)
            return false;
          break;
        }
        if (IC_AND_EQU<=expression.code && expression.code<=IC_SUB_EQU &&
            !expression.locked) {
          const auto &target=code[expression.left],&rhs=code[expression.right];
          const auto rhs_reg=ICLocalReg(rhs);
          const bool qword=expression.type==target.type &&
              IsInt(target.type) && TypeSize(target.type)==8 &&
              IsInt(rhs.type) && TypeSize(rhs.type)==8;
          CDirectAddress direct;
          if (qword && rhs_reg && DirectAddress(code,target,direct)) {
            CCodeOut::CSourceLine source(out,expression.line_num);
            out.Memory(CMemOp::Update,target.type,direct.base,direct.index,direct.shift,
                       direct.disp,ICCompoundOp(expression.code),rhs_reg);
            if (out.failed) return false;
            break;
          }
          if (qword && target.local_reg &&
              (rhs_reg || rhs.code==IC_CALL || rhs.code==IC_CALL_INDIRECT)) {
            CCodeOut::CSourceLine source(out,expression.line_num);
            if (!rhs_reg && !EmitValue(out,code,expression.right,1,stack_slots,rhs.type))
              return false;
            // ICAddSubEctEqu writes the destination register in place.
            const COptRhs arg{COptRhsKind::Reg,0,rhs_reg};
            out.Instruction(ICBinaryRhs(ICCompoundOp(expression.code),arg,
                                        target.local_reg));
            break;
          }
        }
      }
      [[fallthrough]];
    default:
      if (node.code==IC_RETURN_VAL && node.left!=NO_IC && IsInt(type) &&
          code[node.left].code==IC_IMM_I64) {
        CCodeOut::CSourceLine source_line(out,code[node.left].line_num);
        out.MoveImmediate(0,code[node.left].data);
      } else if (node.left != NO_IC &&
          !EmitValue(out, code, node.left, 0, stack_slots,
                     node.code == IC_RETURN_VAL ? type : code[node.left].type))
        return false;
      if (node.code == IC_RETURN_VAL) {
        if (catch_depth) {
          // A catch runs on the throw stack. Restore RSP before the epilogue
          // reads saved registers and the return address from this frame.
          constexpr uint8_t rsp=4,rbp=5;
          const auto disp=-int64_t(frame_slots-1)*8;
          const auto first=disp<INT32_MIN ? INT32_MIN : disp;
          out.Memory(CMemOp::Lea,RT_I64,rbp,16,0,first,rsp);
          if (disp!=first)
            out.Memory(CMemOp::Lea,RT_I64,rsp,16,0,disp-first,rsp);
        }
        out.LabelBranch(node,IC_JMP,code[node.right].data);
      }
      break;
    }
  }
  return true;
}

// HolyC handlers can call native adapters. Save the SysV caller-saved registers
// as well as RBX, which the HolyC calling convention allows callees to change.
static constexpr uint8_t irq_regs[]{0,1,2,3,6,7,8,9,10,11};

static void ICLocalVarInit(CCodeOut &out,int32_t size,uint8_t value)
{
  out.Bytes(0x48,0x8B,0xC4,0x48,0x57); // MOV RAX,RSP / PUSH RDI
  out.Bytes(0x48,0x8B,0xF8,0x48,0xC7,0xC1); // MOV RDI,RAX / MOV RCX,imm32
  out.Immediate(size,4);
  out.Bytes(0xB0,value,0xF3,0x48,0xAA); // MOV AL,value / REP STOSB
  out.Bytes(0x48,0x5F); // POP RDI
}

static bool EmitFunction(CCodeOut &out, CCodeCtrl &coc, uint32_t root,
                         CRawType type,const CHashFun *fun,int frame_init)
{
  unsigned stack_slots = 0;
  const bool interrupt = fun && (fun->cls.flags & FF_INTERRUPT);
  const auto frame_size=fun ? static_cast<int32_t>(-fun->cls.size) : 0;
  if (fun) {
    out.Bytes(0x55,0x48,0x8B,0xEC); // PUSH RBP / MOV RBP,RSP
    if (frame_size)
      out.StackAdjust(-frame_size);
    if (interrupt)
      for (auto reg : irq_regs) {
        if (reg >= 8)
          out.Bytes(0x41);
        out.Bytes(0x50+(reg&7)); // PUSH reg
        ++stack_slots;
      }
    else if (frame_init>=0)
      ICLocalVarInit(out,frame_size,frame_init);
    stack_slots+=1+frame_size/8+out.LocalsEnter();
  }
  if ((root == NO_IC || coc.first != NO_IC) &&
      !EmitBody(out, coc, type, stack_slots, fun != nullptr))
    return false;
  if (root != NO_IC) {
    CCodeOut::CTraceSpan trace(out,coc.code[root]);
    out.stack_base=stack_slots;
    if (!EmitValue(out,coc.code,root,0,stack_slots,type))
      return false;
  }
  if (fun) {
    out.LocalsLeave();
    if (interrupt)
      for (unsigned i=sizeof(irq_regs); i; --i) {
        auto reg=irq_regs[i-1];
        if (reg >= 8)
          out.Bytes(0x41);
        out.Bytes(0x58+(reg&7)); // POP reg
      }
    if (frame_size && frame_size<=INT16_MAX)
      out.Bytes(0xC9); // LEAVE
    else {
      if (frame_size)
        out.StackAdjust(frame_size);
      out.Bytes(0x5D); // POP RBP
    }
  }
  if (interrupt) {
    if (fun->cls.flags & FF_HASERRCODE)
      out.StackAdjust(8);
    out.Bytes(0x48,0xCF); // IRETQ
  } else if (fun && fun->arg_cnt && FunPopsArgs(*fun)) {
    out.Bytes(0xC2); // RET imm16
    out.Immediate(8 * fun->arg_cnt, 2);
  } else
    out.Bytes(0xC3); // RET
  return true;
}

static bool SizeFunction(CCodeOut &out,CCodeCtrl &coc,uint32_t root,
                         CRawType type,const CHashFun *fun,int frame_init,uint64_t mask,
                         CICTraceSpan *spans,unsigned first_pass=7)
{
  constexpr uint64_t layout_passes=0x380;
  CTraceImage image;
  for (unsigned pass=0;;pass++) {
    const unsigned stage=first_pass+pass<9 ? first_pass+pass : 9;
    const bool tracing=mask&(uint64_t{1}<<stage);
    out.SetTraceSpans(tracing ? spans : nullptr,tracing && spans ? &image : nullptr);
    if (tracing)
      coc.cmp->pass=stage;
    out.size=0;
    if (!EmitFunction(out,coc,root,type,fun,frame_init) || out.failed ||
        out.size>INT32_MAX) {
      out.SetTraceSpans(nullptr);
      return false;
    }
    if (tracing)
      COCTraceCode(stage,spans,out.TraceCount(),image.Data());
    // Each round preserves earlier selections and assembly offsets.
    if (pass==32)
      break;
    const bool changed=OptPass789A(coc.code,coc.Count());
    if (!changed && !((mask&layout_passes)>>(stage+1)))
      break;
  }
  out.SetTraceSpans(nullptr);
  return true;
}

struct CTraceSpans
{
  CICTraceSpan *items=nullptr;
  ~CTraceSpans() {if (items) Free(items);}
};

uint8_t *COCCompile(CCodeCtrl &coc, uint32_t root, CRawType type,
                    CHashFun *fun, CAOT *aot, size_t *bytes)
{
  if (coc.failed || !coc.GoToLabelsDefined())
    return nullptr;
  auto *cc=coc.cmp;
  if (cc)
    cc->flags=(cc->flags&~CCF_PASS_TRACE_PRESENT) |
              (coc.trace_present ? CCF_PASS_TRACE_PRESENT : 0);
  const uint64_t mask=coc.trace_present ? cc->saved_pass_trace : 0;
  const auto trace_pass=[&](unsigned pass) {
    if (mask&(uint64_t{1}<<pass)) {
      cc->pass=pass;
      COCTracePass(coc,pass);
    }
  };
  trace_pass(0);
  OptPass01(coc.code,coc.Count());
  trace_pass(1);
  OptPass02(coc.code,coc.Count());
  trace_pass(2);
  const bool no_reg_var = GetOptionCpp(OPTf_NO_REG_VAR);
  COptRegPlan locals;
  if (fun) {
    OptPass3(coc.code,coc.Count(),*fun,locals,no_reg_var);
    if (coc.cmp)
      for (unsigned i=0;i<locals.count;i++)
        if (locals.regs[i].automatic && locals.regs[i].m->size<8)
          NarrowRegWarning(*coc.cmp,*locals.regs[i].m,*fun);
  }
  trace_pass(3);
  OptPass4(coc.code,coc.Count());
  trace_pass(4);
  OptPass5(coc.code,coc.Count());
  trace_pass(5);
  OptPass6(coc.code,coc.Count(),fun,no_reg_var);
  trace_pass(6);
  for (uint32_t i=0;i<coc.Count();i++) {
    coc.code[i].branch_end=0;
    coc.code[i].short_branch=false;
    coc.code[i].elide_branch=false;
    if (coc.code[i].code==IC_LABEL)
      coc.code[i].data=UINT64_MAX;
  }
  CTraceSpans trace;
  if (mask&0x780)
    trace.items=reinterpret_cast<CICTraceSpan *>(
        MAlloc((size_t(coc.Count())+1)*sizeof(CICTraceSpan),CurrentTask()->data_heap));
  // Keep sizing and emission on the same compile-time setting.
  const int frame_init=fun && sys_var_init_flag ? sys_var_init_val : -1;
  CFloatConsts float_consts;
  const bool use_imm64=aot && GetOptionCpp(OPTf_USE_IMM64);
  CCodeOut size(nullptr,aot,locals,float_consts,use_imm64);
  if (!SizeFunction(size,coc,root,type,fun,frame_init,mask,trace.items))
    return nullptr;
  const auto reserved_code=size.size;
  auto total_size=reserved_code;
  if (coc.has_misc_data)
    for (uint32_t i = 0; i < coc.Count(); ++i) {
      auto &node = coc.code[i];
      if (node.code != IC_STR_CONST)
        continue;
      if (node.left > INT32_MAX - total_size)
        return nullptr;
      node.right = total_size;
      total_size += node.left;
    }
  auto float_start=total_size;
  if (float_consts.count>(INT32_MAX-total_size)/sizeof(uint64_t))
    return nullptr;
  total_size+=float_consts.count*sizeof(uint64_t);
  auto *result = MAlloc(total_size, CurrentTask()->code_heap);
  if (!result)
    return nullptr;
  const auto reserved_size=total_size;
  if (!aot && size.needs_jit_layout) {
    // The allocation bounds determine which JIT addresses fit in 32 bits.
    size.JitRange(result,reserved_size);
    if (!SizeFunction(size,coc,root,type,fun,frame_init,mask,trace.items,9) ||
        size.size>reserved_code) {
      Free(result);
      return nullptr;
    }
    auto shrink=reserved_code-size.size;
    if (shrink && coc.has_misc_data)
      for (uint32_t i=0;i<coc.Count();i++)
        if (coc.code[i].code==IC_STR_CONST)
          coc.code[i].right-=shrink;
    float_start-=shrink;
    total_size-=shrink;
  }
  if (coc.asm_first)
    AsmLabelsLayout(*coc.asm_first);
  CDbgInfo *dbg_info = nullptr;
  const uint32_t base = aot ? aot->size : reinterpret_cast<uintptr_t>(result);
  if (fun && coc.min_line) {
    const CDbgInfo info{coc.min_line, coc.max_line, {}};
    dbg_info = reinterpret_cast<CDbgInfo *>(CAlloc(info.Size(), CurrentTask()->data_heap));
    if (!dbg_info) {
      Free(result);
      return nullptr;
    }
    dbg_info->min_line = info.min_line;
    dbg_info->max_line = info.max_line;
    auto *lines = reinterpret_cast<uint32_t *>(
        reinterpret_cast<uint8_t *>(dbg_info) + offsetof(CDbgInfo, body));
    lines[0] = base;
    lines[info.max_line - info.min_line + size_t{1}] = base + total_size;
  }
  CCodeOut out(result,aot,locals,float_consts,use_imm64,float_start);
  constexpr uint64_t final_pass=uint64_t{1}<<10;
  if (mask&final_pass) {
    cc->pass=10;
    out.SetTraceSpans(trace.items);
  }
  out.JitRange(result,reserved_size);
  if (dbg_info)
    out.SourceMap(*dbg_info,base);
  if (!EmitFunction(out,coc,root,type,fun,frame_init) || out.failed ||
      out.size!=size.size ||
      (coc.asm_first && !AsmPublish(*coc.asm_first, result))) {
    Free(dbg_info);
    Free(result);
    return nullptr;
  }
  if (dbg_info)
    fun->cls.sym.dbg_info = dbg_info;
  if (coc.has_misc_data)
    for (uint32_t i = 0; i < coc.Count(); ++i) {
      const auto &node = coc.code[i];
      if (node.code == IC_STR_CONST)
        MemCpy(result + node.right, reinterpret_cast<const void *>(node.data),
               node.left);
    }
  COCFloatConstsCopy(result+float_start,float_consts);
  if (mask&final_pass)
    COCTraceCode(10,trace.items,out.TraceCount(),result);
  if (cc && (cc->opts&OPTF_TRACE))
    TraceCode(result,total_size);
  if (cc) {
    cc->pass=10;
    cc->saved_pass_trace=cc->pass_trace;
  }
  if (bytes)
    *bytes = total_size;
  return result;
}
