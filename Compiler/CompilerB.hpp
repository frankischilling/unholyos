#pragma once

#include "../Kernel/KernelB.hpp"
#include "CompilerA.hpp"

enum CmpTemplate : uint8_t
{
  CMP_TEMPLATE_INC,CMP_TEMPLATE_DEC,CMP_TEMPLATE_MOD,
  CMP_TEMPLATE_LESS,CMP_TEMPLATE_GREATER,CMP_TEMPLATE_LESS_EQU,
  CMP_TEMPLATE_GREATER_EQU,CMP_TEMPLATE_STRLEN,CMP_TEMPLATE_RDTSC,
  CMP_TEMPLATE_SIGN_I64,CMP_TEMPLATE_FSTP,CMP_TEMPLATE_FLD,
  CMP_TEMPLATE_SQR,CMP_TEMPLATE_ABS,CMP_TEMPLATE_SQRT,CMP_TEMPLATE_SIN,
  CMP_TEMPLATE_COS,CMP_TEMPLATE_TAN,CMP_TEMPLATE_ATAN,
  CMP_TEMPLATE_COUNT
};

constexpr size_t CM_CONSTS_NUM=16;

struct CFloatConsts
{
  struct Block
  {
    Block *next=nullptr;
    uint64_t bits[CM_CONSTS_NUM];
  };

  Block first;
  Block *last=&first;
  size_t count=0;

  ~CFloatConsts();
};

size_t COCFloatConstFind(CFloatConsts &pool,uint64_t bits,bool add);
void COCFloatConstsCopy(uint8_t *dst,const CFloatConsts &pool);

class CTraceImage
{
public:
  ~CTraceImage();
  void Put(size_t offset,uint8_t byte)
  {
    if (offset<capacity || Reserve(offset+1))
      image[offset]=byte;
  }
  void Copy(size_t offset,const uint8_t *src,size_t bytes);
  const uint8_t *Data() const {return failed ? nullptr : image;}

private:
  bool Reserve(size_t bytes);
  uint8_t *image=nullptr;
  size_t capacity=0;
  bool failed=false;
};

class CCodeOut
{
public:
  explicit CCodeOut(uint8_t *buf,CAOT *aot,const COptRegPlan &locals,
                    CFloatConsts &float_consts,bool use_imm64,size_t float_start=0)
      : buf(buf),aot(aot),locals(locals),float_consts(float_consts),
        float_start(float_start),use_imm64(use_imm64)
  {
  }

  void SourceMap(CDbgInfo &info,uint32_t base)
  {
    source_lines=reinterpret_cast<uint32_t *>(
        reinterpret_cast<uint8_t *>(&info)+offsetof(CDbgInfo,body));
    source_min=info.min_line;
    source_max=info.max_line;
    source_base=base;
  }

  void RecordSourceLine()
  {
    if (source_line && !*source_line)
      *source_line=source_base+source_offset;
  }

  class CSourceLine
  {
  public:
    CSourceLine(CCodeOut &out,uint32_t line)
        : out(out), previous(out.source_line)
    {
      if (out.source_lines)
        out.SetSourceLine(out.source_min<=line && line<=out.source_max
            ? out.source_lines+(line-out.source_min) : nullptr);
    }

    ~CSourceLine()
    {
      if (out.source_lines)
        out.SetSourceLine(previous);
    }

  private:
    CCodeOut &out;
    uint32_t *previous;
  };

  void SetTraceSpans(CICTraceSpan *spans,CTraceImage *image=nullptr)
  {
    trace_spans=spans;
    trace_count=0;
    trace_image=image;
  }

  size_t TraceCount() const {return trace_count;}
  bool Tracing() const {return trace_spans!=nullptr;}

  class CTraceSpan
  {
  public:
    CTraceSpan(CCodeOut &out,const CIntermediateCode &node)
        : out(out),node(node),start(out.size) {}

    ~CTraceSpan()
    {
      if (out.trace_spans && node.trace && out.size>start)
        out.trace_spans[out.trace_count++]={&node,start,out.size-start};
    }

  private:
    CCodeOut &out;
    const CIntermediateCode &node;
    size_t start;
  };

  template <class... T> void Bytes(T... bytes)
  {
    (Byte(static_cast<uint8_t>(bytes)), ...);
  }

  void MoveRAX(uint64_t bits)
  {
    Bytes(0x48, 0xB8);
    Immediate(bits, 8);
  }

  void RipAddress()
  {
    if (aot) {
      const size_t rip = aot->size + size;
      MoveRAX(rip);
      if (buf && !AOTRelAdd(*aot, rip + 2, nullptr, nullptr, IET_ABS_ADDR))
        failed = true;
    } else
      MoveRAX(buf ? reinterpret_cast<uintptr_t>(buf + size) : 0);
  }

  void Instruction(const CCodeBytes &ins)
  {
    if (!ins.count)
      failed=true;
    for (unsigned i=0;i<ins.count;i++) Byte(ins.bytes[i]);
  }

  void Memory(CMemOp op,CRawType type,uint8_t base,
              uint8_t index=16,uint8_t shift=0,int32_t disp=0,
              uint8_t group=0,uint8_t update_reg=0)
  {
    Instruction(ICModr1(op,type,base,index,shift,disp,group,update_reg));
  }

  bool MovSegment(const CIntermediateCode *code,const CIntermediateCode &node)
  {
    const auto op=OptSegmentLoad(code,node);
    if (op!=IC_FS && op!=IC_GS && op!=IC_MOV_FS && op!=IC_MOV_GS)
      return false;
    const bool field=op==IC_MOV_FS || op==IC_MOV_GS;
    const auto &base=field?code[code[node.left].left]:node;
    CSourceLine line(*this,base.line_num);
    // OptPass789A.HC uses ICZero before the segment override. MOV
    // preserves the resulting flags for GetRFlags and Carry.
    MoveImmediate(0,0);
    Byte(op==IC_FS || op==IC_MOV_FS?0x64:0x65);
    Memory(CMemOp::Load,field?node.type:RT_I64,0,16,0,
           field?int32_t(code[node.left].data):0);
    return true;
  }

  void PushReg(uint8_t reg)
  {
    if (reg>=8)
      Byte(0x49);
    Byte(0x50+(reg&7));
  }

  void PushMem(CRawType type,uint8_t base,uint8_t index,uint8_t shift,
                int32_t disp)
  {
    const bool wide=TypeSize(type)==8;
    Memory(wide?CMemOp::Push:CMemOp::Load,type,base,index,shift,disp,wide?0:3);
    if (!wide)
      Bytes(0x48,0x53); // PUSH RBX
  }

  bool RipAddressable(const void *symbol,int32_t addend,unsigned suffix=0)
  {
    if (!aot) {
      const auto target=reinterpret_cast<uintptr_t>(symbol)+addend;
      return target<=INT32_MAX && JitRel32(target,0);
    }
    if (int64_t(addend)-suffix<INT32_MIN)
      return false;
    if (!addend)
      return true;
    const auto *block=AOTBinBlkFind(*aot,symbol);
    // Keep both endpoints within the module's signed 32-bit span.
    return block && 0<=int64_t(block->rip)+addend &&
                    int64_t(block->rip)+addend<=INT32_MAX;
  }

  bool RipMemory(CMemOp op,CRawType type,const void *symbol,int32_t addend,
                 uint8_t group=0,unsigned suffix=0)
  {
    return RipInstruction(ICModr1(op,type,CMEM_RIP,16,0,0,group),symbol,addend,suffix);
  }

  bool RipInstruction(CCodeBytes ins,const void *symbol,int32_t addend,unsigned suffix=0)
  {
    if (ins.count<4 || !RipAddressable(symbol,addend,suffix))
      return false;
    // RIP advances past any immediate following the displacement.
    if (aot) {
      if (buf && !AOTRelAdd(*aot,aot->size+size+ins.count-4,symbol,nullptr,
                            IET_REL_I32,int64_t(addend)-suffix))
        failed=true;
    } else {
      const auto target=reinterpret_cast<uintptr_t>(symbol)+addend;
      const auto disp=target-(jit_base+size+ins.count+suffix);
      for (unsigned i=0;i<4;i++)
        ins.bytes[ins.count-4+i]=disp>>(8*i);
    }
    Instruction(ins);
    return true;
  }

  bool PushRip(CRawType type,const void *symbol,int32_t addend)
  {
    const bool wide=TypeSize(type)==8;
    if (!RipMemory(wide?CMemOp::Push:CMemOp::Load,type,symbol,addend,wide?0:3))
      return false;
    if (!wide)
      Bytes(0x48,0x53); // PUSH RBX
    return true;
  }

  void PushImm(uint64_t bits)
  {
    const auto value=static_cast<int64_t>(bits);
    if (INT8_MIN<=value && value<=INT8_MAX)
      Bytes(0x6A,bits);
    else if (INT32_MIN<=value && value<=INT32_MAX) {
      Byte(0x68);
      Immediate(bits,4);
    } else if (bits<=UINT32_MAX) {
      Byte(0xBB); // MOV EBX,imm32
      Immediate(bits,4);
      PushReg(3);
    } else {
      Bytes(0x48,0xBB); // MOV RBX,imm64
      Immediate(bits,8);
      PushReg(3);
    }
  }

  void AddSub(bool inc,uint64_t amount)
  {
    if (amount==uint64_t(int64_t(int8_t(amount))))
      Bytes(0x48,0x83,inc?0xC0:0xE8,amount);
    else if (amount==uint64_t(int64_t(int32_t(amount)))) {
      Bytes(0x48,inc?0x05:0x2D);
      Immediate(amount,4);
    } else {
      Bytes(0x48,0xBA); // MOV RDX,imm64
      Immediate(amount,8);
      Bytes(0x48,inc?0x01:0x29,0xD0);
    }
  }

  void MoveImmediate(uint8_t reg,uint64_t bits)
  {
    const auto low=reg&7;
    const auto mod=0xC0|(low<<3)|low;
    const auto value=int64_t(bits);
    const bool high=reg>=8;
    // BackLib.HC::ICMov uses XOR for zero and small positive immediates.
    if (bits<=UINT8_MAX || (value>=INT8_MIN && value<0)) {
      if (value>=0) {
        if (high) Byte(0x4D);
        Bytes(0x33,mod);
        if (!bits) return;
      }
      if (reg>=4) Byte(high?0x41:0x40);
      Bytes(0xB0+low,bits);
      if (value<0)
        Bytes(high?0x4D:0x48,0x0F,0xBE,mod);
    } else if (bits<=UINT32_MAX || (value>=INT32_MIN && value<0)) {
      if (high) Byte(0x41);
      Byte(0xB8+low);
      Immediate(bits,4);
      if (value<0)
        Bytes(high?0x4D:0x48,0x63,mod);
    } else {
      Bytes(high?0x49:0x48,0xB8+low);
      Immediate(bits,8);
    }
  }

  void LocalMove(uint8_t dst,uint8_t src)
  {
    Bytes(0x48|(src>=8?4:0)|(dst>=8?1:0),0x89,0xC0|((src&7)<<3)|(dst&7));
  }

  void CompareRegisters(uint8_t left,uint8_t right)
  {
    Bytes(0x48|(right>=8?4:0)|(left>=8?1:0),0x39,
          0xC0|((right&7)<<3)|(left&7));
  }

  void LocalLoad(uint8_t reg)
  {
    LocalMove(0,reg);
  }

  void LocalStore(uint8_t reg)
  {
    LocalMove(reg,0);
  }

  unsigned LocalsEnter()
  {
    for (unsigned i=0;i<locals.count;i++)
      PushReg(locals.regs[i].reg);
    // IC_ENTER loads register parameters at their declared width. Locals
    // keep the incoming register value until the HolyC code assigns them.
    for (unsigned i=0;i<locals.count;i++) {
      const auto &reg=locals.regs[i];
      if (reg.offset>=16)
        Memory(CMemOp::Load,ClassRawType(*reg.m->member_class),
               5,16,0,reg.offset,reg.reg);
    }
    return locals.count;
  }

  void LocalsLeave()
  {
    for (unsigned i=locals.count;i;i--) {
      const auto reg=locals.regs[i-1].reg;
      if (reg>=8)
        Byte(0x49);
      Byte(0x58+(reg&7));
    }
  }

  void StringAddress(size_t offset,uint8_t reg=0)
  {
    // OptPass789A places each string in the same buffer as its ICLea.
    Bytes(reg<8?0x48:0x4C,0x8D,0x05|((reg&7)<<3));
    Immediate(offset-(size+4),4);
  }

  void PushStringAddress(size_t offset)
  {
    needs_jit_layout=true;
    if (aot || (jit_base && jit_base<=INT32_MAX &&
                jit_span<=INT32_MAX-jit_base)) {
      Byte(0x68); // PUSH imm32
      if (aot && buf && !AOTRelAdd(*aot,aot->size+size,nullptr,nullptr,IET_ABS_ADDR))
        failed=true;
      Immediate((aot?aot->size:jit_base)+offset,4);
    } else {
      Bytes(0x48,0x8D,0x1D); // LEA RBX,[RIP+disp32]
      Immediate(offset-(size+4),4);
      PushReg(3);
    }
  }

  void RelAddress(const void *symbol, const char *name = nullptr)
  {
    if (name)
      Bytes(0x48, 0xB8); // MOV RAX,imm64
    else
      Bytes(0x48, 0x8D, 0x05); // LEA RAX,[RIP+disp32]
    if (buf && !AOTRelAdd(*aot, aot->size + size, symbol, name))
      failed = true;
    Immediate(0, name ? 8 : 4);
  }

  void ImportAddress(CHashSrcSym &sym)
  {
    Byte(0xB8); // MOV EAX,imm32
    if (buf && !AOTImportAdd(*aot,sym,aot->size+size,IET_IMM_U32))
      failed=true;
    Immediate(0,4);
    Bytes(0x48,0x63,0xC0); // MOVSXD RAX,EAX
  }

  void RelCall(const void *symbol)
  {
    Byte(0xE8); // CALL rel32
    if (buf && !AOTRelAdd(*aot,aot->size+size,symbol,nullptr,IET_REL_I32))
      failed=true;
    Immediate(0,4);
  }

  void ImportCall(CHashSrcSym &sym,uint32_t disp=0)
  {
    if (use_imm64)
      Bytes(0x48,0xBB); // MOV RBX,imm64
    else
      Byte(0xE8); // CALL rel32
    if (buf && !AOTImportAdd(*aot,sym,aot->size+size,
                             use_imm64 ? IET_IMM_I64 : IET_REL_I32))
      failed=true;
    Immediate(use_imm64 ? 0 : disp,use_imm64 ? 8 : 4);
    if (use_imm64)
      Bytes(0xFF,0xD3); // CALL RBX
  }

  void AOTPowCall()
  {
    auto *symbol=AOTSystemSymbol(*aot,"SYS_POW");
    if (!symbol) {
      failed=true;
      return;
    }
    if (symbol->sym.hash.type&HTF_IMPORT)
      ImportCall(symbol->sym,0u-static_cast<uint32_t>(aot->size+size+5));
    else
      RelCall(symbol);
  }

  void JitRange(const uint8_t *base,size_t span)
  {
    jit_base=reinterpret_cast<uintptr_t>(base);
    jit_span=span;
  }

  void JitCall(uintptr_t target,bool indirect)
  {
    if (!indirect && JitRel32(target,5)) {
      Byte(0xE8);
      Immediate(target-(jit_base+size+4),4);
      return;
    }
    Bytes(0x48,0xBB); // MOV RBX,imm64
    Immediate(target,8);
    Bytes(0xFF,indirect?0x13:0xD3); // CALL [RBX] or CALL RBX
  }

  bool needs_jit_layout=false;

  void HeapGlblAddress(CAOTHeapGlbl &glbl)
  {
    Bytes(0x48, 0xB8); // MOV RAX,imm64
    if (buf && !AOTHeapGlblRefAdd(glbl, aot->size + size))
      failed = true;
    Immediate(0, 8);
  }

  bool Asm(CAsm &as)
  {
    if (buf && !AsmEmit(as, buf, size))
      return false;
    const auto bytes=AsmLayout(as,size);
    if (trace_image)
      trace_image->Copy(size,AsmBytes(as),bytes);
    size+=bytes;
    return true;
  }

  bool AOT() const { return aot != nullptr; }
  bool failed = false;
  bool r9_live=false;

  // A call is an opaque R9 clobber. Spill before evaluating its target
  // or arguments, so those expressions may also use the temporary.
  bool SpillR9()
  {
    bool saved=r9_live;
    if (saved) {
      Bytes(0x41,0x51); // PUSH R9
      r9_live=false;
    }
    return saved;
  }

  void RestoreR9(bool saved)
  {
    if (saved) Bytes(0x41,0x59); // POP R9
    r9_live=saved;
  }

  void Immediate(uint64_t bits, unsigned bytes)
  {
    for (unsigned i = 0; i < bytes; ++i)
      Byte(bits >> (8 * i));
  }

  void StackAdjust(int32_t bytes)
  {
    const auto amount=bytes<0 ? -int64_t(bytes) : bytes;
    const auto op=bytes<0 ? 0xEC : 0xC4;
    if (amount<=INT8_MAX)
      Bytes(0x48,0x83,op,amount);
    else {
      Bytes(0x48,0x81,op);
      Immediate(amount,4);
    }
  }

  size_t Branch(CICode op,bool short_branch=false)
  {
    if (short_branch) {
      Bytes(op==IC_JMP?0xEB:op==IC_BR_ZERO?0x74:0x75,0);
      return size;
    }
    if (op == IC_JMP || op == IC_SUB_CALL)
      Bytes(op == IC_JMP ? 0xE9 : 0xE8);
    else
      Bytes(0x0F, op == IC_BR_ZERO ? 0x84 : 0x85);
    Immediate(0, 4);
    return size;
  }

  void PatchBranch(size_t end, size_t target,bool short_branch=false)
  {
    if (!buf)
      return;
    int64_t disp=static_cast<int64_t>(target)-static_cast<int64_t>(end);
    if (short_branch && (disp<INT8_MIN || disp>INT8_MAX)) {
      failed=true;
      return;
    }
    if (disp<INT32_MIN || disp>INT32_MAX) {
      failed=true;
      return;
    }
    unsigned width=short_branch?1:4;
    for (unsigned i=0;i<width;i++)
      buf[end-width+i]=static_cast<uint32_t>(disp)>>(8*i);
  }

  void LabelBranch(CIntermediateCode &node,CICode op,size_t target)
  {
    if (node.elide_branch) {
      // OptPass789A drops the jump itself. A return value still has
      // its own IC_RETURN_VAL before that jump in the reference.
      if (node.code==IC_RETURN_VAL && node.left!=NO_IC)
        RecordSourceLine();
      return;
    }
    auto end=Branch(op,node.short_branch);
    if (end>INT32_MAX) failed=true;
    node.branch_end=static_cast<uint32_t>(end);
    PatchBranch(end,target,node.short_branch);
  }

  size_t ConditionBranch(uint8_t condition,bool short_branch=false)
  {
    if (short_branch)
      Bytes(0x70+condition,0);
    else {
      Bytes(0x0F,0x80+condition);
      Immediate(0,4);
    }
    return size;
  }

  void LabelConditionBranch(CIntermediateCode &node,uint8_t condition,size_t target)
  {
    auto end=ConditionBranch(condition,node.short_branch);
    if (end>INT32_MAX) failed=true;
    node.branch_end=static_cast<uint32_t>(end);
    PatchBranch(end,target,node.short_branch);
  }

  bool ICSwitch(CIntermediateCode &node,const CIntermediateCode *code,
                unsigned stack_slots);

  void Extend(CRawType type, uint8_t modrm)
  {
    switch (TypeSize(type)) {
    case 1:
      Bytes(0x48, 0x0F, IsUnsigned(type) ? 0xB6 : 0xBE, modrm);
      break;
    case 2:
      Bytes(0x48, 0x0F, IsUnsigned(type) ? 0xB7 : 0xBF, modrm);
      break;
    case 4:
      if (IsUnsigned(type))
        Bytes(0x8B, modrm);
      else
        Bytes(0x48, 0x63, modrm);
      break;
    }
  }

  void Load(CRawType type)
  {
    if (TypeSize(type) == 8)
      Bytes(0x48, 0x8B, 0x00); // MOV RAX,[RAX]
    else
      Extend(type, 0x00);
  }

  void Store(CRawType type)
  {
    size_t width = TypeSize(type);
    if (width == 8)
      Byte(0x48);
    else if (width == 2)
      Byte(0x66);
    Bytes(width == 1 ? 0x88 : 0x89, 0x02); // MOV [RDX],AL/AX/EAX/RAX
  }

  void SetBool(uint8_t condition)
  {
    Bytes(0x0F, 0x90 + condition, 0xC0); // SETcc AL
    Bytes(0x0F, 0xB6, 0xC0);             // MOVZX EAX,AL
  }

  void Test(uint8_t reg=0)
  {
    const auto low=reg&7;
    Bytes(reg>=8?0x4D:0x48,0x85,0xC0|(low<<3)|low);
  }

  void TestImmediate(uint32_t mask)
  {
    // ICAndBranch tests the smallest accumulator width that holds the mask.
    if (mask<=UINT8_MAX)
      Bytes(0xA8,mask);
    else if (mask<=UINT16_MAX) {
      Bytes(0x66,0xA9);
      Immediate(mask,2);
    } else {
      Byte(0xA9);
      Immediate(mask,4);
    }
  }

  void FloatMem(uint8_t opcode, uint8_t op, unsigned slot)
  {
    Byte(opcode);
    Bytes((slot ? 0x44 : 0x04) + (op << 3), 0x24);
    if (slot)
      Byte(slot * 8);
  }

  void FloatConstant(uint8_t opcode,uint8_t op,uint64_t bits)
  {
    const auto index=COCFloatConstFind(float_consts,bits,!buf);
    if (index==SIZE_MAX) {
      failed=true;
      return;
    }
    Bytes(opcode,0x05|(op<<3)); // x87 m64fp [RIP+disp32]
    Immediate(buf ? float_start+index*sizeof(bits)-(size+4) : 0,4);
  }

  void ToFloat(CRawType type, unsigned slot)
  {
    if (type != RT_F64) {
      FloatMem(0xDF, 5, slot); // FILD
      FloatMem(0xDD, 3, slot); // FSTP
    }
  }

  void Convert(CRawType from, CRawType to)
  {
    if (!IsVoid(from) && !IsVoid(to) && (from == RT_F64) != (to == RT_F64)) {
      Bytes(0x50); // PUSH RAX
      if (to == RT_F64)
        ToFloat(from, 0);
      else {
        FloatMem(0xDD, 0, 0); // FLD
        FloatMem(0xDD, 1, 0); // FISTTP
      }
      Bytes(0x58); // POP RAX
    }
  }

  void DropPair()
  {
    Bytes(0x48, 0x8D, 0x64, 0x24, 16); // LEA RSP,[RSP+16]
  }

  size_t size = 0;
  unsigned stack_base=0;

private:
  bool JitRel32(uintptr_t target,size_t ins_len)
  {
    needs_jit_layout=true;
    // Branch relaxation can move the instruction within the allocation.
    auto fits=[&](uintptr_t next) {
      auto disp=target-next;
      return disp==uint64_t(int64_t(int32_t(disp)));
    };
    return jit_base && fits(jit_base+ins_len) && fits(jit_base+jit_span);
  }

  uintptr_t jit_base=0;
  size_t jit_span=0;
  void SetSourceLine(uint32_t *line)
  {
    // Finish the range emitted by the current node before changing scope.
    if (source_offset!=size) RecordSourceLine();
    source_line=line;
    source_offset=size;
  }

  void Byte(uint8_t byte)
  {
    if (buf)
      buf[size] = byte;
    else if (trace_image)
      trace_image->Put(size,byte);
    ++size;
  }

  uint8_t *buf;
  CAOT *aot;
  const COptRegPlan &locals;
  CFloatConsts &float_consts;
  size_t float_start;
  bool use_imm64;
  uint32_t *source_lines=nullptr,*source_line=nullptr;
  uint32_t source_min=0,source_max=0,source_base=0;
  size_t source_offset=0;
  CICTraceSpan *trace_spans=nullptr;
  CTraceImage *trace_image=nullptr;
  size_t trace_count=0;
};


bool EmitFunction(CCodeOut &out,CCodeCtrl &coc,uint32_t root,
                  CRawType type,const CHashFun *fun,int frame_init);

uint8_t CmpCondition(CICode op,bool uns);
struct CBranchMemory
{
  CDirectAddress address;
  const void *symbol;
};

bool ICBranchMemory(CCodeOut &out,const CIntermediateCode *code,
                    const CIntermediateCode &node,CBranchMemory &mem,unsigned suffix=0);
void ICBranchMemOp(CCodeOut &out,CMemOp op,CRawType type,const CBranchMemory &mem,
                    uint8_t reg=0,unsigned suffix=0);
bool ICCmpAndBranch(CCodeOut &out,const CIntermediateCode *code,
                    CIntermediateCode &branch,const CIntermediateCode &cmp);
bool ICTestAndBranch(CCodeOut &out,const CIntermediateCode *code,
                     CIntermediateCode &branch,const CIntermediateCode &condition);
bool EmitBitTestBranch(CCodeOut &out,const CIntermediateCode *code,
                        const CIntermediateCode &operand,unsigned bit,CIntermediateCode &branch);
bool ICLoadAsmAddr(CCodeOut &out,const CIntermediateCode &node,uint8_t reg=0);
void ICBinaryAsmAddr(CCodeOut &out,CICode op,const CIntermediateCode &left,
                     const CIntermediateCode &right);
bool ICAsmDistanceResult(CCodeOut &out,CICode op,bool use_r9);
enum class CValueUse
{
  Value,
  ToI64,
  Convert
};
bool EmitValue(CCodeOut &out, const CIntermediateCode *code, uint32_t index,
               unsigned depth, unsigned slots, CRawType type,
               CValueUse use = CValueUse::Value);
constexpr bool ICIsAddEct(CICode op)
{
  return op == IC_ADD || op == IC_AND || op == IC_OR || op == IC_XOR;
}
bool EmitLocalAddSubConst(CCodeOut &out,const CIntermediateCode *code,
                          const CIntermediateCode &node,bool used,
                          unsigned depth,unsigned stack_slots);
bool ICAddSubStore(CCodeOut &out, const CIntermediateCode *code,
                   const CIntermediateCode &rhs, CRawType type,
                   const CDirectAddress &dst);
uint8_t ICBitEquGroup(CICode op,uint64_t value,uint8_t &bit);
bool ICRegBitEqu(CCodeOut &out, CICode op, uint8_t reg, uint64_t value);
bool ICRegArithmetic(CCodeOut &out, const CIntermediateCode *code,
                     const CIntermediateCode &rhs, uint8_t reg);
bool ICAddSubEctEqu(CCodeOut &out, const CIntermediateCode *code,
                    const CIntermediateCode &node, unsigned stack_slots);
void ICBinaryOperands(CCodeOut &out,bool use_r9);
void IntBinary(CCodeOut &out,CICode op,bool uns);
bool ICDirectLeft(CCodeOut &out,const CIntermediateCode *code,
                  const CIntermediateCode &node,const void *symbol,
                  CIntermediateCode *branch=nullptr);
uint8_t FltArithGroup(CICode op,bool reverse);
bool ICFOpStore(CCodeOut &out,const CIntermediateCode *code,
                const CIntermediateCode &node);
uint16_t ICBuiltInFloatConst(uint64_t bits,bool no_builtin_const);
bool FltConst(const CIntermediateCode &node, uint64_t &bits);
void FltLoadConst(CCodeOut &out, uint64_t bits);
bool ICFPush(CCodeOut &out, const CIntermediateCode *code,
             const CIntermediateCode &node);
uint8_t FltBranchCondition(CICode op);
uint8_t FltBranchCompare(CCodeOut &out,CICode op,CRawType left,CRawType right);
void FltBranchCompareX87(CCodeOut &out,CRawType left,bool keep_right);
void FltEqualityFlags(CCodeOut &out,CRawType left,CRawType right);
void FltBinary(CCodeOut &out,const CIntermediateCode &node,
               CRawType left,CRawType right,unsigned stack_slots);
bool ICFCmpAndBranch(CCodeOut &out, const CIntermediateCode *code,
                     CIntermediateCode &branch, const CIntermediateCode &cmp);
void ICFOpEqu(CCodeOut &out,CICode op,uint8_t base,int32_t disp,
              bool stack_result=false);
bool ICFIncDec(CCodeOut &out, const CIntermediateCode *code,
               const CIntermediateCode &node, bool used);
bool ICRaxCompound(CCodeOut &out,CICode code,CRawType type,
                    const void *rip_symbol,int32_t disp,bool used,uint8_t local_reg=0);
void ICCompoundAssign(CCodeOut &out,CIntermediateCode node,
                      const CIntermediateCode &rhs,CRawType left,CRawType right,
                      bool by_val,unsigned stack_slots,
                      uint8_t local_reg=0,const COptAddress *frame=nullptr);
bool ICLockedUpdate(CCodeOut &out, CICode op, CRawType type, bool postfix);
bool ICUnary(CCodeOut &out,CICode op,CRawType type);
bool ICAddSubEctImm(CCodeOut &out,const CIntermediateCode *code,
                    const CIntermediateCode &target,CICode op,uint64_t value);
bool ICDirectIncDec(const CIntermediateCode *code,const CIntermediateCode &node);
void ICRegIncDec(CCodeOut &out,const CIntermediateCode &node,uint8_t reg,
                 bool read_old,bool read_new);
void ICMinMax(CCodeOut &out,CICode op);
bool EmitBitOp(CCodeOut &out,const CIntermediateCode *code,
               const CIntermediateCode &node,unsigned depth,unsigned slots,bool used);
void ICModU64(CCodeOut &out);
void ICSwap(CCodeOut &out,CICode op,uint8_t left,uint8_t right);
void ICPort(CCodeOut &out,CICode op,bool immediate,uint8_t port);
bool ICCopyTemplate(CCodeOut &out, CmpTemplate id, bool dont_push_pop = false);
bool ICFTemplateFun(CCodeOut &out, CICode op, CRawType type,
                    bool dont_push_pop = false);
uintptr_t CmpSysExport(const char *name);
