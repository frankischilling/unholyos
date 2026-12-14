#include "CompilerA.hpp"
#include "../Kernel/KernelB.hpp"

bool OptArgFrame(const CHashFun &fun)
{
  if (!(fun.cls.flags&FF_DOT_DOT_DOT))
    return true;
  // PrsDotDotDot adds two members after the fixed parameters without
  // increasing arg_cnt. Only argc is a register candidate.
  const int64_t offset=16+8LL*fun.arg_cnt;
  bool argc=false,argv=false;
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next) {
    if (!(m->flags&MLF_DOT_DOT_DOT))
      continue;
    if (!m->member_class || m->member_class->ptr_stars_cnt ||
        ClassRawType(*m->member_class)!=RT_I64 || (m->flags&MLF_STATIC) || m->size!=8)
      return false;
    auto *dim=m->dim.next;
    if (!argc && m->offset==offset && !dim && m->dim.total_cnt==1)
      argc=true;
    else if (!argv && m->offset==offset+8 && dim && !dim->next &&
             dim->cnt==127 && dim->total_cnt==1 && m->dim.total_cnt==127)
      argv=true;
    else
      return false;
  }
  return argc && argv;
}

static bool OptArgSlot(const CHashFun &fun,const CMemberLst &m)
{
  if (m.size!=8 || m.offset<16 || m.offset%8)
    return false;
  const auto slot=uint64_t(m.offset-16)/8;
  if (m.flags&MLF_DOT_DOT_DOT)
    return (fun.cls.flags&FF_DOT_DOT_DOT) && slot==fun.arg_cnt;
  return slot<fun.arg_cnt;
}

// OptPass012 has already established the operand tree. Score each frame
// member by direct dereferences, rejecting addresses that escape the lvalue.
static bool OptFrameMember(const CHashFun &fun,const CMemberLst &m)
{
  if (!m.member_class || m.dim.next ||
      m.dim.total_cnt!=1 || (m.flags&MLF_STATIC) ||
      m.reg==REG_NONE)
    return false;
  auto type=ClassRawType(*m.member_class);
  // OptPass3.HC considers F64 only for a named register or an
  // explicit reg request. Ordinary F64 locals stay in their frame.
  const bool requested=m.reg==REG_ALLOC || (m.reg>=0 && m.reg<16);
  if (!IsInt(type) && !(type==RT_F64 && requested))
    return false;
  int64_t width=TypeSize(type);
  if (m.offset<0)
    return m.size==width && !(m.offset%width) &&
           m.offset>=fun.cls.size && m.offset<=-width &&
           (width==8 || fun.cls.size>=INT32_MIN+64);
  return OptArgSlot(fun,m);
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

static bool OptFrameAccess(const CIntermediateCode &node,const CMemberLst &m)
{
  if (node.code!=IC_DEREF || !m.member_class || node.dim || !node.cls)
    return false;
  const auto type=ClassRawType(*m.member_class);
  if (node.cls==m.member_class && node.type==type)
    return true;
  // OptPass4.HC maps by frame displacement. The lvalue's class still
  // selects signedness, pointer stride or the floating-point operation.
  return (IsInt(type) || type==RT_F64) && TypeSize(type)==8 && TypeSize(node.type)==8 &&
         node.type==ClassRawType(*node.cls);
}

static bool OptDirectFrameAccess(const CHashFun &fun,
                                 const CIntermediateCode &node,int64_t offset)
{
  auto width=TypeSize(node.type);
  if (!width)
    return false;
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
    if (offset==m->offset && m->size>=int64_t(width) &&
        !(m->flags&MLF_STATIC) && !m->dim.next &&
        m->dim.total_cnt==1 && OptFrameAccess(node,*m))
      return offset<0?offset>=fun.cls.size && offset<=-int64_t(width):
          OptArgSlot(fun,*m);
  return false;
}

static unsigned OptFrameWidth(const CIntermediateCode &node,bool right,bool displaced)
{
  // BackC.HC addresses both operands of these instructions. A queue
  // entry needs room for next and last, even when it is a nested field.
  const auto op=node.code;
  if (op==IC_QUE_INS || op==IC_QUE_INS_REV)
    return sizeof(CQue);
  if (IC_SWAP_U8<=op && op<=IC_SWAP_I64)
    return 1U<<(op-IC_SWAP_U8);
  if (op==IC_EQU_EQU || op==IC_NOT_EQU)
    return 1;
  if (right)
    return op==IC_ASSIGN && node.cls && node.cls->ptr_stars_cnt &&
           node.type==RT_I64 && !displaced ? 1:0;
  if (op==IC_STRLEN && !displaced)
    return 1;
  if (op==IC_MOD_U64)
    return 8;
  if (op==IC_QUE_INIT || op==IC_QUE_REM)
    return sizeof(CQue);
  if (op==IC_PUSH && !node.runtime && node.type==RT_I64)
    return 1;
  if (IC_BT<=op && op<=IC_LBTC && !displaced)
    return 8;
  return op==IC_DEREF?TypeSize(node.type):0;
}

static bool OptBoundedFrameAccess(const CHashFun &fun,
                                  const CIntermediateCode &node,int64_t offset,
                                  int64_t origin,bool right=false)
{
  // OptPass3.HC charges a frame LEA to the member whose address was
  // taken. Keep a displaced field address inside its original record.
  const auto width=OptFrameWidth(node,right,offset!=origin);
  if (!width || node.dim)
    return false;
  // argv is the start of the caller's trailing words. Its declared
  // dimension is a parser convention, not the number of words supplied.
  if ((fun.cls.flags&FF_DOT_DOT_DOT) && origin==24+8LL*fun.arg_cnt &&
      offset>=origin && (node.code==IC_DEREF || node.code==IC_PUSH))
    return true;
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
    if (!(m->flags&(MLF_STATIC|MLF_DOT_DOT_DOT)) && m->size>=int64_t(width) &&
        origin==m->offset && offset>=origin &&
        (node.code!=IC_DEREF || offset!=origin || width<uint64_t(m->size)) &&
        (node.code==IC_DEREF || offset==origin ||
         (m->member_class && !m->dim.next && m->dim.total_cnt==1 &&
          ClassRawType(*m->member_class)==RT_AGGREGATE)) &&
        uint64_t(offset)-uint64_t(origin)<=uint64_t(m->size)-width &&
        (m->offset<0 ? m->offset>=fun.cls.size && m->size<=-m->offset :
         m->offset>=16 && !(m->offset%8) && m->size==8 &&
         uint64_t(m->offset-16)/8<fun.arg_cnt))
      return true;
  return false;
}

static bool OptFrameIndex(const CIntermediateCode *code,uint32_t count,uint32_t i,
                          const CHashFun &fun,int64_t offset,int64_t origin)
{
  // PrsUnaryModifier leaves the array dimension on the base of the ADD.
  // OptPass3.HC counts that LEA against the array's owner before OptPass4
  // combines the index and displacement.
  const auto &add=code[i];
  if (add.code!=IC_ADD || add.left>=i || add.right>=i || i+1>=count ||
      code[i+1].code!=IC_DEREF || code[i+1].left!=i || offset<origin ||
      origin<INT32_MIN || origin<fun.cls.size || offset>INT32_MAX)
    return false;
  // Taking &a[i] casts the ADD itself, bypassing the element load.
  if (i+2<count && code[i+2].code==IC_HOLYC_TYPECAST && code[i+2].left==i)
    return false;
  const auto &base=code[add.left];
  const auto *element=code[i+1].cls;
  if (base.code!=IC_HOLYC_TYPECAST || !base.dim || base.dim->next ||
      base.dim->cnt<=0 || base.dim->total_cnt!=1 || !element || element->size<=0 ||
      base.cls!=element+1 || !base.cls->ptr_stars_cnt)
    return false;
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next) {
    if (origin!=m->offset || !m->member_class || (m->flags&MLF_STATIC))
      continue;
    if ((m->flags&MLF_DOT_DOT_DOT) && (fun.cls.flags&FF_DOT_DOT_DOT) &&
        origin==24+8LL*fun.arg_cnt && offset==origin &&
        m->dim.next==base.dim && m->member_class==element)
      return true;
    if ((origin<0 ? m->size>-origin : !OptArgSlot(fun,*m)) ||
        m->size<=offset-origin || base.dim->cnt>(m->size-(offset-origin))/element->size)
      continue;
    if (m->dim.next==base.dim && m->member_class==element && offset==origin)
      return true;
    // This includes the integer views installed by CmpIntMembers.
    if (!m->dim.next && !m->member_class->ptr_stars_cnt)
      for (auto *field=m->member_class->member_lst_and_root;field;field=field->next)
        if (field->offset==offset-origin && field->dim.next==base.dim &&
            field->member_class==element && !(field->flags&MLF_STATIC))
          return true;
  }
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
         !OptDirectFrameAccess(fun,node,offset))) {
      int64_t derived;
      if (!exact_reg && OptFrameAddress(code,count,i,derived))
        continue; // Check the users of the derived address.
      if (!bounded_access || (!OptBoundedFrameAccess(fun,node,offset,origin) &&
                              !OptFrameIndex(code,count,i,fun,offset,origin)))
        return true;
      *bounded_access=true;
    }
    if (node.code!=IC_CALL && node.code!=IC_CALL_INDIRECT &&
        node.code!=IC_CALL_TRY && node.code!=IC_GET_LABEL &&
        node.code!=IC_JMP && node.code!=IC_SUB_CALL &&
        node.code!=IC_BR_ZERO && node.code!=IC_BR_NOT_ZERO &&
        node.code!=IC_RETURN_VAL && node.code!=IC_RET &&
        frame_ref(node.right,offset,1,&origin)) {
      if (!bounded_access || !OptBoundedFrameAccess(fun,node,offset,origin,true))
        return true;
      *bounded_access=true;
    }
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

// PrsSwitch emits a local CALL and RET around a start block. They share
// the caller's frame. A catch return instead names its IC_CATCH_ENTRY.
bool OptSubSwitch(const CIntermediateCode *code,uint32_t count,
                  const CIntermediateCode &node,unsigned &depth)
{
  switch (node.code) {
    case IC_SUB_ENTRY:
      ++depth;
      return true;
    case IC_RET:
      if (!depth || node.right!=NO_IC)
        return false;
      --depth;
      return true;
    case IC_SUB_CALL:
      if (node.right<count && code[node.right].code==IC_LABEL) {
        const auto entry=code[node.right].next;
        return entry<count && code[entry].code==IC_SUB_ENTRY;
      }
      return false;
    default:
      return false;
  }
}

static void OptMemberScore(const CIntermediateCode *code,uint32_t count,
                           COptMemberVar &mv)
{
  for (uint32_t i=0;i<count;i++) {
    int64_t offset;
    if (OptFrameRef(code,count,i,offset) &&
        mv.offset_start<=offset && offset<mv.offset_end) {
      ++mv.lea_balance;
      ++mv.score;
    } else if (OptFrameAccess(code[i],*mv.m) &&
               OptFrameRef(code,count,code[i].left,offset) && offset==mv.offset_start) {
      --mv.lea_balance;
      ++mv.score;
    }
  }
  // PrsTypeCast can append another lvalue for the same RBP node. The
  // reference replaces the original view. Count one load per address.
  if (mv.lea_balance<0) {
    mv.score+=mv.lea_balance;
    mv.lea_balance=0;
  }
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
  // ICPushRegs saves registers in ascending order.
  auto pos=plan.count++;
  while (pos && plan.regs[pos-1].reg>reg) {
    plan.regs[pos]=plan.regs[pos-1];
    --pos;
  }
  plan.regs[pos]={&m,m.offset,reg,m.reg==REG_UNDEF || m.reg==REG_ALLOC};
}

template<size_t N>
static void OptRegAssign(COptRegPlan &plan,COptMemberVar *mv,size_t count,
                         const uint8_t (&regs)[N],bool non_ptr)
{
  size_t pos=0;
  for (size_t i=0;i<count && pos<N;i++) {
    auto &m=*mv[i].m;
    if (!mv[i].offset_start || (non_ptr && m.member_class->ptr_stars_cnt))
      continue;
    while (pos<N && OptRegUsed(plan,nullptr,regs[pos]))
      ++pos;
    if (pos<N) {
      OptRegAdd(plan,m,regs[pos++]);
      mv[i].offset_start=0;
    }
  }
}

static void OptRegVars(const CIntermediateCode *code,uint32_t count,
                       const CHashFun &fun,COptRegPlan &plan,bool bounded_access)
{
  size_t capacity=0;
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
    ++capacity;
  COptMemberVar local[16],*mv=local;
  if (capacity>16) {
    mv=reinterpret_cast<COptMemberVar *>(MAlloc(capacity*sizeof(*mv),MemTaskHeap(nullptr)));
    if (!mv)
      return;
  }
  size_t member_cnt=0;
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next) {
    if (!m->member_class || (m->reg!=REG_UNDEF && m->reg!=REG_ALLOC) ||
        (m->reg!=REG_ALLOC && ClassRawType(*m->member_class)==RT_F64))
      continue;
    const int64_t width=m->size>0?m->size:1;
    if (m->offset>INT64_MAX-width)
      continue;
    auto &entry=mv[member_cnt++];
    entry={m->reg==REG_ALLOC?INT64_MAX/2:0,m->offset,m->offset+width,0,m};
    OptMemberScore(code,count,entry);
  }

  // OptPass3.HC sorts before dropping unused members and exposed addresses.
  // Equal scores depend on the pivot and swaps in Kernel/QSort.HC.
  QSortNative(mv,member_cnt,sizeof(*mv),OptMVCompare);
  size_t j=0;
  for (size_t i=0;i<member_cnt && mv[i].score;i++) {
    auto &m=*mv[i].m;
    if (!OptFrameMember(fun,m))
      continue;
    if (mv[i].lea_balance || (bounded_access && OptFrameExposed(code,count,fun,&m))) {
      m.reg=REG_NONE;
      continue;
    }
    mv[j++]=mv[i];
  }
  constexpr uint8_t reg_vars[]{6,7,10,11,14,15};
  constexpr uint8_t non_ptr_vars[]{12,13};
  if (j>sizeof(reg_vars))
    OptRegAssign(plan,mv,j,non_ptr_vars,true);
  OptRegAssign(plan,mv,j,reg_vars,false);
  if (mv!=local)
    Free(mv);
}

void OptLabelUses(CIntermediateCode *code,uint32_t count)
{
  // OptLabelLinks has resolved direct branches. IC_GET_LABEL keeps the
  // original catch and untry addresses passed to SysTry.
  for (uint32_t i=0;i<count;i++) {
    const auto &node=code[i];
    switch (node.code) {
      case IC_JMP: case IC_SUB_CALL: case IC_RETURN_VAL:
      case IC_BR_ZERO: case IC_BR_NOT_ZERO: case IC_GET_LABEL:
        if (node.right<count && code[node.right].code==IC_LABEL)
          ++code[node.right].data;
        break;
      case IC_SWITCH: case IC_NOBOUND_SWITCH:
        if (auto *sw=reinterpret_cast<const CSwitchTable *>(node.data))
          ++code[sw->dft].data;
        break;
      default:
        break;
    }
  }
}

bool OptAsmRegSafe(const uint8_t *bytes,size_t size)
{
  // The flag saves and spin waits in Kernel/Job.HC neither read frame
  // members nor touch the registers used for locals and temporaries.
  for (size_t i=0;i<size;i++)
    switch (bytes[i]) {
      case 0x90:                       // NOP
      case 0x9C: case 0x9D:           // PUSHFD, POPFD
      case 0xFA: case 0xFB:           // CLI, STI
        break;
      case 0xF3:
        if (++i==size || bytes[i]!=0x90) // PAUSE
          return false;
        break;
      default:
        return false;
    }
  return true;
}

void OptPass3(CIntermediateCode *code,uint32_t count,CHashFun &fun,
              COptRegPlan &plan,bool no_reg_var)
{
  plan.count=0;
  fun.used_reg_mask&=~OPT_LOCAL_REGS;
  fun.clobbered_reg_mask&=~OPT_LOCAL_REGS;
  bool safe=OptArgFrame(fun);
  bool opaque_asm=false;
  unsigned sub_depth=0;
  for (uint32_t i=0;i<count;i++) {
    code[i].local_reg=0;
    switch (code[i].code) {
      case IC_ASM:
        if (!code[i].asm_reg_safe)
          opaque_asm=true;
        break;
      case IC_GET_RAX: case IC_SET_RAX:
        // OptPass3.HC allows register locals around the accumulator.
        break;
      case IC_SUB_CALL: case IC_SUB_ENTRY: case IC_RET:
        if (!OptSubSwitch(code,count,code[i],sub_depth))
          safe=false;
        break;
      case IC_CALL_TRY: case IC_CATCH_ENTRY: case IC_GET_LABEL:
        safe=false;
        break;
      default:
        if (OptContextTransfer(code[i]) || ICExplicitProcessorState(code[i]))
          safe=false;
        break;
    }
  }

  if (sub_depth)
    safe=false;
  bool bounded_access=false;
  const bool frame_exposed=safe && !opaque_asm &&
      OptFrameExposed(code,count,fun,nullptr,&bounded_access);

  if (safe) {
    // Assembly can observe explicit register locals even without a HolyC read.
    for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
      if (m->reg>=0 && m->reg<16 && (OPT_LOCAL_REGS&(1U<<m->reg)) &&
          !OptRegUsed(plan,m,m->reg) && OptFrameMember(fun,*m) &&
          !OptFrameExposed(code,count,fun,m))
        OptRegAdd(plan,*m,m->reg);
  }

  if (safe && !opaque_asm && !no_reg_var && !frame_exposed)
    OptRegVars(code,count,fun,plan,bounded_access);

  // An explicit request that could not be honored must not be reported
  // as an allocated register in the function's member metadata.
  for (auto *m=fun.cls.member_lst_and_root;m;m=m->next)
    if (m->reg>=0 && m->reg<16 && !OptRegUsed(plan,m,0))
      m->reg=REG_NONE;

  for (unsigned r=0;r<plan.count;r++) {
    auto &reg=plan.regs[r];
    reg.m->reg=reg.reg;
    fun.used_reg_mask|=uint32_t{1}<<reg.reg;
    for (uint32_t i=0;i<count;i++) {
      int64_t offset;
      if (OptFrameAccess(code[i],*reg.m) &&
          OptFrameRef(code,count,code[i].left,offset) && offset==reg.offset)
        code[i].local_reg=reg.reg;
    }
  }
}
