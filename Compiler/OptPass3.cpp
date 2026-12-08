#include "CompilerA.hpp"

extern "C" {
void RandI16HC(),RandU16HC(),RandI32HC(),RandU32HC(),RandI64HC(),RandU64HC();
}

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

static bool OptFrameAddress(const CIntermediateCode *code,uint32_t count,
                            uint32_t index,int64_t &offset,int64_t *origin=nullptr)
{
  if (OptFrameRef(code,count,index,offset)) {
    if (origin)
      *origin=offset;
    return true;
  }
  if (index>=count)
    return false;
  const auto op=code[index].code;
  if (op!=IC_ADD_CONST && op!=IC_SUB_CONST && op!=IC_HOLYC_TYPECAST)
    return false;
  COptAddress address;
  if (!OptAddress(code,index,address,origin) || address.base!=NO_IC || address.index!=NO_IC)
    return false;
  offset=address.disp;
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

static bool OptBoundedFrameAccess(const CHashFun &fun,
                                  const CIntermediateCode &node,int64_t offset,
                                  int64_t origin)
{
  const auto width=TypeSize(node.type);
  if (node.code!=IC_DEREF || node.dim || !width)
    return false;
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
    if (!(m->flags&(MLF_STATIC|MLF_DOT_DOT_DOT)) && m->size>=int64_t(width) &&
        origin==m->offset && offset>=origin &&
        (offset!=origin || width<uint64_t(m->size)) &&
        uint64_t(offset)-uint64_t(origin)<=m->size-width &&
        (m->offset<0 ? m->offset>=fun.cls.size && m->size<=-m->offset :
         m->offset>=16 && !(m->offset%8) && m->size==8 &&
         uint64_t(m->offset-16)/8<fun.arg_cnt))
      return true;
  return false;
}

static bool OptFrameExposed(const CIntermediateCode *code,uint32_t count,
                            const CHashFun &fun,const CMemberLst *named=nullptr,
                            bool *bounded_access=nullptr)
{
  // A fixed displacement can belong to a single stack member. Keep the
  // whole-frame rule for an address carried into arbitrary expressions.
  const bool exact_reg=named && named->reg>=0 && named->reg<16;
  auto frame_ref=[&](uint32_t index,int64_t &offset,unsigned width=1,
                     int64_t *origin=nullptr) {
    if (exact_reg && !OptFrameRef(code,count,index,offset))
      return false;
    if (!exact_reg && !OptFrameAddress(code,count,index,offset,origin))
      return false;
    if (exact_reg && origin)
      *origin=offset;
    return !named || (offset>=named->offset ?
        uint64_t(offset)-uint64_t(named->offset)<uint64_t(named->size) :
        uint64_t(named->offset)-uint64_t(offset)<width);
  };
  for (uint32_t i=0;i<count;i++) {
    const auto &node=code[i];
    // A string node's left/right fields are byte count and data offset,
    // and calls use right for argument count, not an operand index.
    if (node.code==IC_STR_CONST)
      continue;
    int64_t offset,origin;
    if (node.locked && node.left < count &&
        code[node.left].code == IC_DEREF &&
        frame_ref(code[node.left].left,offset))
      return true;
    if (frame_ref(node.left,offset,node.code==IC_DEREF ? TypeSize(node.type) : 1,&origin) &&
        (code[node.left].code!=IC_RBP ||
         !OptDirectFrameAccess(fun,node,offset,exact_reg ? named : nullptr))) {
      int64_t derived;
      if (!exact_reg && OptFrameAddress(code,count,i,derived))
        continue; // Check the users of the derived address.
      if (!bounded_access || !OptBoundedFrameAccess(fun,node,offset,origin))
        return true;
      *bounded_access=true;
    }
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

static uint32_t OptRegScore(const CIntermediateCode *code,uint32_t count,
                            const CHashFun &fun,const COptRegPlan &plan,
                            const CMemberLst &member)
{
  if ((member.reg!=REG_UNDEF && member.reg!=REG_ALLOC) ||
      OptRegUsed(plan,&member,0) || !OptFrameMember(fun,member))
    return 0;
  return OptMemberScore(code,count,member);
}

struct CScoredRegMember
{
  CMemberLst *member;
  uint32_t score;
};

template<size_t N>
static void OptRegRank(CScoredRegMember (&rank)[N],CMemberLst &member,uint32_t score)
{
  for (size_t pos=0;pos<N;pos++) {
    const auto &entry=rank[pos];
    if (!entry.member || (member.reg!=entry.member->reg?
                          member.reg==REG_ALLOC:score>entry.score)) {
      for (size_t i=N-1;i>pos;i--)
        rank[i]=rank[i-1];
      rank[pos]={&member,score};
      return;
    }
  }
}

template<size_t N,size_t M>
static void OptRegAssign(COptRegPlan &plan,const CScoredRegMember (&rank)[N],
                          const uint8_t (&regs)[M])
{
  size_t pos=0;
  for (auto reg:regs) {
    if (OptRegUsed(plan,nullptr,reg))
      continue;
    while (pos<N && rank[pos].member && OptRegUsed(plan,rank[pos].member,0))
      ++pos;
    if (pos==N || !rank[pos].member)
      break;
    OptRegAdd(plan,*rank[pos++].member,reg);
  }
}

static bool OptLocalCallSymbol(const CHashFun &fun)
{
  const auto &sym=fun.cls.sym;
  return !(fun.cls.flags&(FF__EXTERN|FF_INTERRUPT|FF_INTERNAL)) &&
         !fun.ext_lst && !sym.import_name &&
         !(sym.hash.type&(HTF_IMPORT|HTF_UNRESOLVED));
}

static bool OptNativeRandEntry(const uint8_t *entry)
{
  const auto address=reinterpret_cast<uintptr_t>(entry);
  // These KUtils.asm adapters preserve the local registers. RandStep in
  // KMathB.cpp only uses task state and the timestamp counter.
  return address==reinterpret_cast<uintptr_t>(RandI16HC) ||
         address==reinterpret_cast<uintptr_t>(RandU16HC) ||
         address==reinterpret_cast<uintptr_t>(RandI32HC) ||
         address==reinterpret_cast<uintptr_t>(RandU32HC) ||
         address==reinterpret_cast<uintptr_t>(RandI64HC) ||
         address==reinterpret_cast<uintptr_t>(RandU64HC);
}

static uint16_t OptCallFrameMask(const CIntermediateCode &node,bool aot)
{
  if (node.code==IC_CALL && node.data) {
    const auto &fun=*reinterpret_cast<const CHashFun *>(node.data);
    if (!(fun.cls.flags&CF_EXTERN) && fun.exe_addr) {
      // In a JIT direct call the emitter embeds this exact entry. An AOT
      // import or a writable JIT slot can bind a different callee.
      if (!aot && OptNativeRandEntry(fun.exe_addr))
        return 0;
      if (fun.cls.sym.dbg_info && OptLocalCallSymbol(fun))
        return fun.clobbered_reg_mask&OPT_LOCAL_REGS;
    }
  }
  return OPT_LOCAL_REGS;
}

void OptPass3(CIntermediateCode *code,uint32_t count,CHashFun &fun,
              COptRegPlan &plan,bool no_reg_var,bool aot)
{
  plan.count=plan.shadow_bytes=0;
  fun.used_reg_mask&=~OPT_LOCAL_REGS;
  bool safe=!(fun.cls.flags&FF_DOT_DOT_DOT), has_asm=false;
  bool stack_access=false;
  uint16_t call_clobbers=0;
  bool has_self_call=false;
  // AOT resolves the current symbol within the module. The JIT's unresolved
  // call goes through the writable exe_addr slot.
  const bool local_self=aot && OptLocalCallSymbol(fun);
  auto self_call=[&](const CIntermediateCode &node) {
    return node.code==IC_CALL && node.data==reinterpret_cast<uintptr_t>(&fun);
  };
  for (uint32_t i=0;i<count;i++) {
    code[i].local_reg=0;
    switch (code[i].code) {
      case IC_ASM:
        has_asm=true;
        break;
      case IC_GET_RBP: case IC_GET_RSP:
        stack_access=true;
        break;
      case IC_GET_RAX: case IC_SET_RAX:
        // OptPass3.HC allows register locals around the accumulator.
        break;
      case IC_CALL: case IC_CALL_INDIRECT:
        if (local_self && self_call(code[i]))
          has_self_call=true;
        else {
          code[i].call_frame_mask=OptCallFrameMask(code[i],aot);
          call_clobbers|=code[i].call_frame_mask;
        }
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

  bool bounded_access=false;
  const bool frame_exposed=safe && !has_asm &&
      OptFrameExposed(code,count,fun,nullptr,&bounded_access);
  plan.frame_observable=!safe || has_asm || stack_access || frame_exposed;
  // OptPass789A.HC saves all assigned local registers at entry. Keep the
  // conservative mask for assembly and raw frame access, and propagate
  // the masks of callees through ordinary generated functions.
  fun.clobbered_reg_mask=(fun.clobbered_reg_mask&~OPT_LOCAL_REGS) |
      (plan.frame_observable ? OPT_LOCAL_REGS : call_clobbers);
  // A self-call has the effects already counted in this function.
  if (has_self_call)
    for (uint32_t i=0;i<count;i++)
      if (self_call(code[i]))
        code[i].call_frame_mask=fun.clobbered_reg_mask&OPT_LOCAL_REGS;

  if (safe) {
    // Assembly can observe explicit register locals even without a HolyC read.
    for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
      if (m->reg>=0 && m->reg<16 && (OPT_LOCAL_REGS&(1U<<m->reg)) &&
          !OptRegUsed(plan,m,m->reg) && OptFrameMember(fun,*m) &&
          !OptFrameExposed(code,count,fun,m))
        OptRegAdd(plan,*m,m->reg);
  }

  if (safe && !has_asm && !no_reg_var && !frame_exposed) {
    // CInit.HC orders REGG_LOCAL_VARS by register number. OptPass3.HC
    // uses R12/R13 for nonpointers when the general set is too small.
    constexpr uint8_t reg_vars[]{6,7,10,11,14,15};
    constexpr uint8_t non_ptr_vars[]{12,13};
    CScoredRegMember ranked[8]{},non_ptr_ranked[2]{};
    unsigned candidates=0;
    for (auto *m=fun.cls.member_lst_and_root;m;m=m->next) {
      if (const auto score=OptRegScore(code,count,fun,plan,*m)) {
        if (bounded_access && OptFrameExposed(code,count,fun,m)) {
          m->reg=REG_NONE;
          continue;
        }
        ++candidates;
        OptRegRank(ranked,*m,score);
        if (!m->member_class->ptr_stars_cnt)
          OptRegRank(non_ptr_ranked,*m,score);
      }
    }
    if (candidates>sizeof(reg_vars))
      OptRegAssign(plan,non_ptr_ranked,non_ptr_vars);
    OptRegAssign(plan,ranked,reg_vars);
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
    }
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
