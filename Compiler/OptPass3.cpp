#include "CompilerA.hpp"

// OptPass012 has already established the operand tree. Score each frame
// member by direct dereferences, rejecting addresses that escape the lvalue.
static bool OptFrameMember(const CHashFun &fun,const CMemberLst &m)
{
  if (!m.member_class || m.dim.next ||
      m.dim.total_cnt!=1 || (m.flags&(MLF_STATIC|MLF_DOT_DOT_DOT)) ||
      m.reg==REG_NONE)
    return false;
  auto type=ClassRawType(*m.member_class);
  if (type<RT_I8 || type>RT_U64)
    return false;
  int64_t width=TypeSize(type);
  if (m.offset<0)
    return m.size==width && !(m.offset%width) &&
           m.offset>=fun.cls.size && m.offset<=-width &&
           (width==8 || fun.cls.size>=INT32_MIN+64);
  return m.size==8 && m.offset>=16 && !(m.offset%8) &&
         uint64_t(m.offset-16)/8<fun.arg_cnt;
}

static bool OptFrameRef(const CIntermediateCode *code,uint32_t count,
                        uint32_t index,int64_t &offset)
{
  if (index>=count || code[index].code!=IC_RBP)
    return false;
  offset=static_cast<int64_t>(code[index].data);
  return true;
}

static bool OptFrameAccess(const CIntermediateCode &node,const CMemberLst &m,
                           bool named=false)
{
  if (node.code!=IC_DEREF || !m.member_class || node.dim ||
      node.type!=ClassRawType(*m.member_class))
    return false;
  // A pointer retype can address the same register, as in GrUpdateTextBG.
  return node.cls==m.member_class || (named && node.cls && node.cls->ptr_stars_cnt &&
                                                    m.member_class->ptr_stars_cnt);
}

static bool OptDirectFrameAccess(const CHashFun &fun,
                                 const CIntermediateCode &node,int64_t offset,
                                 const CMemberLst *named)
{
  auto width=TypeSize(node.type);
  if (!width)
    return false;
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
    if (offset==m->offset && m->size>=int64_t(width) &&
        !(m->flags&(MLF_STATIC|MLF_DOT_DOT_DOT)) && !m->dim.next &&
        m->dim.total_cnt==1 && OptFrameAccess(node,*m,m==named))
      return offset<0?offset>=fun.cls.size && offset<=-int64_t(width):
          offset>=16 && !(offset%8) && uint64_t(offset-16)/8<fun.arg_cnt;
  return false;
}

static bool OptFrameExposed(const CIntermediateCode *code,uint32_t count,
                            const CHashFun &fun,const CMemberLst *named=nullptr)
{
  // Automatic allocation considers the whole frame because a stack pointer
  // may reach adjacent slots. An explicitly named register has its own check.
  auto frame_ref=[&](uint32_t index,int64_t &offset) {
    if (!OptFrameRef(code,count,index,offset))
      return false;
    return !named || (offset>=named->offset &&
                      uint64_t(offset)-uint64_t(named->offset)<uint64_t(named->size));
  };
  for (uint32_t i=0;i<count;i++) {
    const auto &node=code[i];
    // A string node's left/right fields are byte count and data offset,
    // and calls use right for argument count, not an operand index.
    if (node.code==IC_STR_CONST)
      continue;
    int64_t offset;
    if (node.locked && node.left < count &&
        code[node.left].code == IC_DEREF &&
        frame_ref(code[node.left].left,offset))
      return true;
    if (frame_ref(node.left,offset) && !OptDirectFrameAccess(fun,node,offset,named))
      return true;
    if (node.code!=IC_CALL && node.code!=IC_CALL_INDIRECT &&
        node.code!=IC_CALL_TRY && node.code!=IC_GET_LABEL &&
        node.code!=IC_JMP && node.code!=IC_SUB_CALL &&
        node.code!=IC_BR_ZERO && node.code!=IC_BR_NOT_ZERO &&
        node.code!=IC_RETURN_VAL && node.code!=IC_RET &&
        frame_ref(node.right,offset))
      return true;
    if (node.code==IC_CALL_INDIRECT &&
        frame_ref(node.call_target,offset))
      return true;
  }
  return false;
}

static bool OptNameEqual(const char *a,const char *b)
{
  if (!a) return false;
  while (*a && *a==*b) {
    ++a;
    ++b;
  }
  return *a==*b;
}

static bool OptContextName(const char *name)
{
  // SysTry saves a register snapshot; TaskContextRestore transfers to a
  // saved task rather than returning through the ordinary call epilogue.
  return OptNameEqual(name,"SysTry") ||
         OptNameEqual(name,"TaskContextRestore") ||
         OptNameEqual(name,"_TASK_CONTEXT_RESTORE");
}

bool OptContextTransfer(const CIntermediateCode &node)
{
  if ((node.code!=IC_CALL && node.code!=IC_ADDR) || !node.data)
    return false;
  const auto &fun=*reinterpret_cast<const CHashFun *>(node.data);
  const auto &sym=fun.cls.sym;
  if (!(fun.cls.flags&(CF_EXTERN|FF__EXTERN)) &&
      !(sym.hash.type&HTF_IMPORT))
    return false;
  if (OptContextName(sym.hash.str) || OptContextName(sym.import_name))
    return true;
  if ((fun.cls.flags&FF__EXTERN) && fun.ext_lst)
    return OptContextName(
        static_cast<const CHashExport *>(fun.ext_lst)->sym.hash.str);
  return false;
}

static uint32_t OptMemberScore(const CIntermediateCode *code,uint32_t count,
                               const CMemberLst &m)
{
  uint32_t score=0;
  for (uint32_t i=0;i<count;i++) {
    int64_t offset;
    if (OptFrameAccess(code[i],m) &&
        OptFrameRef(code,count,code[i].left,offset) && offset==m.offset &&
        score<UINT32_MAX)
      ++score;
  }
  return score;
}

static bool OptRegUsed(const COptRegPlan &plan,const CMemberLst *m,uint8_t reg)
{
  for (unsigned i=0;i<plan.count;i++)
    if (plan.regs[i].m==m || plan.regs[i].reg==reg)
      return true;
  return false;
}

static void OptRegAdd(COptRegPlan &plan,CMemberLst &m,uint8_t reg)
{
  plan.regs[plan.count++]={&m,m.offset,m.offset,reg,m.reg==REG_UNDEF || m.reg==REG_ALLOC};
}

static constexpr uint16_t local_regs=0xFCC0; // REGG_LOCAL_* in KernelA.HH.
static constexpr uint16_t auto_regs=0xF000; // R12..R15

static uint16_t OptCallFrameMask(const CIntermediateCode &node)
{
  if (node.code==IC_CALL && node.data) {
    const auto &fun=*reinterpret_cast<const CHashFun *>(node.data);
    const auto flags=fun.cls.flags;
    if (!(flags&(CF_EXTERN|FF__EXTERN|FF_INTERRUPT)) &&
        fun.exe_addr && fun.cls.sym.dbg_info && !fun.cls.sym.import_name &&
        !(fun.cls.sym.hash.type&(HTF_IMPORT|HTF_UNRESOLVED)))
      return fun.clobbered_reg_mask&local_regs;
  }
  return local_regs;
}

void OptPass3(CIntermediateCode *code,uint32_t count,CHashFun &fun,
              COptRegPlan &plan,bool no_reg_var)
{
  plan.count=plan.shadow_bytes=plan.narrow_args=0;
  fun.used_reg_mask&=~local_regs;
  bool safe=!(fun.cls.flags&FF_DOT_DOT_DOT), has_asm=false;
  bool stack_access=false;
  uint16_t call_clobbers=0;
  for (uint32_t i=0;i<count;i++) {
    code[i].local_reg=0;
    switch (code[i].code) {
      case IC_ASM:
        has_asm=true;
        break;
      case IC_GET_RBP: case IC_GET_RSP:
        stack_access=true;
        break;
      case IC_CALL: case IC_CALL_INDIRECT:
        code[i].call_frame_mask=OptCallFrameMask(code[i]);
        call_clobbers|=code[i].call_frame_mask;
        if (OptContextTransfer(code[i]))
          safe=false;
        break;
      case IC_CALL_TRY: case IC_CATCH_ENTRY:
      case IC_SUB_CALL: case IC_SUB_ENTRY: case IC_RET:
      case IC_GET_LABEL:
        safe=false;
        break;
      default:
        if (OptContextTransfer(code[i]) || ICExplicitProcessorState(code[i]))
          safe=false;
        break;
    }
  }

  const bool frame_exposed=safe && !has_asm && OptFrameExposed(code,count,fun);
  plan.frame_observable=!safe || has_asm || stack_access || frame_exposed;
  // Ordinary generated code saves its assigned local registers at entry.
  // Assembly, raw stack access and opaque callees can make the caller's
  // homes observable. Keep their registers in the conservative mask.
  fun.clobbered_reg_mask=(fun.clobbered_reg_mask&~local_regs) |
      (plan.frame_observable ? local_regs :
       ((local_regs&~auto_regs)|call_clobbers));

  if (safe) {
    // Assembly can observe explicit register locals even without a HolyC read.
    for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
      if (m->reg>=0 && m->reg<16 && (local_regs&(1U<<m->reg)) &&
          !OptRegUsed(plan,m,m->reg) && OptFrameMember(fun,*m) &&
          !OptFrameExposed(code,count,fun,m))
        OptRegAdd(plan,*m,m->reg);
  }

  if (safe && !has_asm && !no_reg_var && !frame_exposed) {
    // As in the reference, prefer R12/R13 for non-pointers, leaving the
    // simpler-addressing R14/R15 for either kind of local.
    for (uint8_t reg=12;reg<=15;reg++) {
      if (OptRegUsed(plan,nullptr,reg))
        continue;
      CMemberLst *best=nullptr;
      uint32_t best_score=0;
      for (auto *m=fun.cls.member_lst_and_root;m;m=m->next) {
        if ((m->reg!=REG_UNDEF && m->reg!=REG_ALLOC) ||
            OptRegUsed(plan,m,reg) || !OptFrameMember(fun,*m) ||
            (reg<14 && m->member_class->ptr_stars_cnt))
          continue;
        uint32_t score=OptMemberScore(code,count,*m);
        if (!score)
          continue;
        if (!best || (m->reg==REG_ALLOC && best->reg!=REG_ALLOC) ||
            (m->reg==best->reg && score>best_score)) {
          best=m;
          best_score=score;
        }
      }
      if (best)
        OptRegAdd(plan,*best,reg);
    }
  }

  // An explicit request that could not be honored must not be reported
  // as an allocated register in the function's member metadata.
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
    if (m->reg>=0 && m->reg<16 && !OptRegUsed(plan,m,0))
      m->reg=REG_NONE;

  int64_t frame_size=(-fun.cls.size+15)&~int64_t(15);
  for (unsigned r=0;r<plan.count;r++) {
    auto &reg=plan.regs[r];
    if (reg.m->size<8) {
      // The reference keeps all 64 bits once a narrow variable gets a register.
      // An opaque call can clobber it, so spill below the original frame slots.
      plan.shadow_bytes+=8;
      reg.home_offset=-frame_size-plan.shadow_bytes;
    } else if (reg.offset>=16 && TypeSize(ClassRawType(*reg.m->member_class))<8)
      plan.narrow_args|=1U<<reg.reg;
    reg.m->reg=reg.reg;
    fun.used_reg_mask|=uint32_t{1}<<reg.reg;
    for (uint32_t i=0;i<count;i++) {
      int64_t offset;
      if (OptFrameAccess(code[i],*reg.m,!reg.automatic) &&
          OptFrameRef(code,count,code[i].left,offset) && offset==reg.offset)
        code[i].local_reg=reg.reg;
    }
  }
}
