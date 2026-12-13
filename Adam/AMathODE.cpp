#include "AMathODE.hpp"
#include "MakeAdam.hpp"

extern "C" uint64_t ODEPower(uint64_t,uint64_t);
extern "C" uint64_t ClampCpp(uint64_t,uint64_t,uint64_t);
extern "C" uint64_t KillCpp(CTask *,uint8_t,uint8_t);
extern "C" void ODEMPTaskHC(),ODEMPDeriveHC(),ODEAdvanceHC();

using F64=COdeF64;

[[gnu::always_inline]] static inline F64 operator+(F64 a, F64 b)
{
  return F64::FromBits(F64AddBits(a.bits, b.bits));
}
[[gnu::always_inline]] static inline F64 operator-(F64 a, F64 b)
{
  return F64::FromBits(F64SubBits(a.bits, b.bits));
}
[[gnu::always_inline]] static inline F64 operator*(F64 a, F64 b)
{
  return F64::FromBits(F64MulBits(a.bits, b.bits));
}
[[gnu::always_inline]] static inline F64 operator/(F64 a, F64 b)
{
  return F64::FromBits(F64DivBits(a.bits, b.bits));
}
[[gnu::always_inline]] static inline bool operator<(F64 a, F64 b)
{
  return F64CompareBits(a.bits, b.bits) < 0;
}
[[gnu::always_inline]] static inline bool operator<=(F64 a, F64 b)
{
  return F64CompareBits(a.bits, b.bits) <= 0;
}
[[gnu::always_inline]] static inline bool operator==(F64 a, F64 b)
{
  return F64CompareBits(a.bits, b.bits) == 0;
}
static F64 Pow(F64 a,F64 b) { return F64::FromBits(ODEPower(a.bits,b.bits)); }
static F64 Clamp(F64 a,F64 b,F64 c) { return F64::FromBits(ClampCpp(a.bits,b.bits,c.bits)); }
static F64 TS() { return F64::FromBits(tSCpp()); }

extern "C" void ODERstPtrs(CMathODE &ode)
{
  const auto n=ode.n_internal;
  auto *ptr=ode.array_base;
  ode.state_internal=ptr; ptr+=n;
  ode.state_scale=ptr;    ptr+=n;
  ode.DstateDt=ptr;       ptr+=n;
  ode.initial_state=ptr;  ptr+=n;
  ode.tmp0=ptr; ptr+=n;
  ode.tmp1=ptr; ptr+=n;
  ode.tmp2=ptr; ptr+=n;
  ode.tmp3=ptr; ptr+=n;
  ode.tmp4=ptr; ptr+=n;
  ode.tmp5=ptr; ptr+=n;
  ode.tmp6=ptr; ptr+=n;
  ode.tmp7=ptr;
}

extern "C" CMathODE *ODENewCpp(int64_t n,uint64_t max_tolerance,uint64_t flags)
{
  if (n<0 || uint64_t(n)>INT64_MAX/(12*sizeof(F64)))
    return nullptr;
  auto *task=CurrentTask();
  auto *ode=reinterpret_cast<CMathODE *>(CAlloc(sizeof(CMathODE),task->data_heap));
  if (!ode)
    return nullptr;
  ode->t_scale=1.0;
  ode->flags=flags;
  ode->n_internal=ode->n=n;
  // Lex.HC uses the kernel power table for these three literals.
  ode->h = F64::FromBits(Pow10I64Cpp(-6));
  ode->h_min = F64::FromBits(Pow10I64Cpp(-64));
  ode->h_max = F64::FromBits(Pow10I64Cpp(32));
  ode->max_tolerance=ode->min_tolerance=ode->tolerance_internal=F64::FromBits(max_tolerance);
  ode->win_task=ode->mem_task=task;
  QueInit(ode->next_mass,ode->last_mass);
  QueInit(ode->next_spring,ode->last_spring);
  const auto size=n*sizeof(F64);
  ode->state=reinterpret_cast<F64 *>(CAlloc(size,task->data_heap));
  ode->array_base=reinterpret_cast<F64 *>(MAlloc(12*size,task->data_heap));
  if (!ode->state || !ode->array_base) {
    Free(ode->state);
    Free(ode->array_base);
    Free(ode);
    return nullptr;
  }
  ODERstPtrs(*ode);
  return ode;
}

extern "C" bool ODEPauseCpp(CMathODE *ode,uint8_t val)
{
  if (!ode)
    return false;
  const auto flags=val ? __atomic_fetch_or(&ode->flags,ODEF_PAUSED,__ATOMIC_ACQ_REL)
                       : __atomic_fetch_and(&ode->flags,~ODEF_PAUSED,__ATOMIC_ACQ_REL);
  if (val)
    while (__atomic_load_n(&ode->flags,__ATOMIC_ACQUIRE)&ODEF_BUSY)
      _YIELD();
  return flags&ODEF_PAUSED;
}

extern "C" void ODEDelCpp(CMathODE *ode)
{
  if (!ode)
    return;
  ODEPauseCpp(ode,true);
  Free(ode->state);
  Free(ode->array_base);
  if (ode->slave_tasks) {
    for (int64_t i=0;i<mp_cnt;i++)
      KillCpp(ode->slave_tasks[i],true,false);
    Free(ode->slave_tasks);
  }
  Free(ode);
}

extern "C" int64_t ODESizeCpp(const CMathODE *ode)
{
  return ode ? MSize2(ode->state)+MSize2(ode->array_base)+MSize2(ode) : 0;
}

static CMass *MassHead(CMathODE &ode) { return reinterpret_cast<CMass *>(&ode.next_mass); }
static CSpring *SpringHead(CMathODE &ode) { return reinterpret_cast<CSpring *>(&ode.next_spring); }

extern "C" void ODESetMassesPtrs(CMathODE &ode,F64 *state,F64 *DstateDt)
{
  auto *ptr1=reinterpret_cast<COrder2D3 *>(state+ode.n);
  auto *ptr2=reinterpret_cast<COrder2D3 *>(DstateDt+ode.n);
  for (auto *tmpm=ode.next_mass;tmpm!=MassHead(ode);tmpm=tmpm->next) {
    tmpm->state=ptr1++;
    tmpm->DstateDt=ptr2++;
  }
}

static bool ODEState2Internal(CMathODE &ode)
{
  if (__atomic_load_n(&ode.flags,__ATOMIC_ACQUIRE)&ODEF_HAS_MASSES) {
    int64_t mass_cnt=0;
    for (auto *tmpm=ode.next_mass;tmpm!=MassHead(ode);tmpm=tmpm->next)
      mass_cnt++;
    const auto max=INT64_MAX/(12*sizeof(F64));
    if (uint64_t(mass_cnt)>(max-ode.n)/6)
      return false;
    const int64_t n=ode.n+6*mass_cnt;
    auto *base=reinterpret_cast<F64 *>(MAlloc(12*n*sizeof(F64),MemTaskHeap(ode.mem_task)));
    if (!base)
      return false;
    Free(ode.array_base);
    ode.n_internal=n;
    ode.array_base=base;
    ODERstPtrs(ode);
    ODESetMassesPtrs(ode,ode.state_internal,ode.state_internal);
    for (auto *tmpm=ode.next_mass;tmpm!=MassHead(ode);tmpm=tmpm->next)
      *tmpm->state=tmpm->saved_state;
  }
  MemCpy(ode.state_internal,ode.state,ode.n*sizeof(F64));
  return true;
}

extern "C" void ODEState2InternalCpp(CMathODE *ode)
{
  if (!ODEState2Internal(*ode))
    RaiseHolyC(0x636f6c6c4145444f); // ODEAlloc
}

extern "C" void ODEInternal2State(CMathODE &ode)
{
  MemCpy(ode.state,ode.state_internal,ode.n*sizeof(F64));
  if (__atomic_load_n(&ode.flags,__ATOMIC_ACQUIRE)&ODEF_HAS_MASSES) {
    ODESetMassesPtrs(ode,ode.state_internal,ode.state_internal);
    for (auto *tmpm=ode.next_mass;tmpm!=MassHead(ode);tmpm=tmpm->next)
      tmpm->saved_state=*tmpm->state;
  }
}

extern "C" void ODERenumCpp(CMathODE *ode)
{
  uint32_t i=0;
  for (auto *tmpm=ode->next_mass;tmpm!=MassHead(*ode);tmpm=tmpm->next)
    tmpm->num=i++;
  i=0;
  for (auto *tmps=ode->next_spring;tmps!=SpringHead(*ode);tmps=tmps->next) {
    tmps->num=i++;
    tmps->end1_num=tmps->end1->num;
    tmps->end2_num=tmps->end2->num;
  }
}

static_assert(offsetof(CMass,next)==0 && offsetof(CSpring,next)==0 &&
              offsetof(CSpring,end1)==16 && offsetof(CSpring,end2)==24 &&
              offsetof(COrder2D3,x)==0 && offsetof(COrder2D3,y)==8 &&
              offsetof(COrder2D3,z)==16);
extern "C" CMass *ODEMassFind(CMass *head,F64 x,F64 y,F64 z,F64 &best_dd);
extern "C" CSpring *ODESpringFind(CSpring *head,F64 x,F64 y,F64 z,F64 &best_dd);

constexpr auto F64_MAX_ODE=F64::FromBits(0x7fefffffffffffff);

extern "C" CMass *MassFindCpp(CMathODE *ode,F64 x,F64 y,F64 z)
{
  auto best=F64_MAX_ODE;
  return ODEMassFind(MassHead(*ode),x,y,z,best);
}

extern "C" CSpring *SpringFindCpp(CMathODE *ode,F64 x,F64 y,F64 z)
{
  auto best=F64_MAX_ODE;
  return ODESpringFind(SpringHead(*ode),x,y,z,best);
}

extern "C" void MassOrSpringFindCpp(CMathODE *ode,CMass **res_mass,CSpring **res_spring,
                                    F64 x,F64 y,F64 z)
{
  auto best=F64_MAX_ODE;
  auto *mass=ODEMassFind(MassHead(*ode),x,y,z,best);
  auto *spring=ODESpringFind(SpringHead(*ode),x,y,z,best);
  if (res_mass)
    *res_mass=spring ? nullptr : mass;
  if (res_spring)
    *res_spring=spring;
}

extern "C" CMass *MassFindNumCpp(CMathODE *ode,int64_t num)
{
  for (auto *tmpm=ode->next_mass;tmpm!=MassHead(*ode);tmpm=tmpm->next)
    if (tmpm->num==num)
      return tmpm;
  return nullptr;
}

extern "C" void ODERstInactiveCpp(CMathODE *ode)
{
  for (auto *tmpm=ode->next_mass;tmpm!=MassHead(*ode);tmpm=tmpm->next)
    tmpm->flags&=~MSF_INACTIVE;
  for (auto *tmps=ode->next_spring;tmps!=SpringHead(*ode);tmps=tmps->next)
    tmps->flags&=~SSF_INACTIVE;
}

extern "C" uint64_t D3NormBits(const F64 *p);
extern "C" uint64_t D3NormSqrBits(const F64 *p);
extern "C" F64 *D3SubCpp(F64 *diff, const F64 *a, const F64 *b);
extern "C" F64 *D3MulCpp(F64 *prod, F64 s, const F64 *a);
extern "C" F64 *D3AddEquCpp(F64 *sum, const F64 *d);
extern "C" F64 *D3SubEquCpp(F64 *diff, const F64 *d);
extern "C" F64 *D3MulEquCpp(F64 *prod, F64 s);
extern "C" F64 *D3DivEquCpp(F64 *quot, F64 s);

static_assert(offsetof(CSpring, f) == 32 &&
              offsetof(CSpring, displacement) == 40 &&
              offsetof(CSpring, flags) == 48 &&
              offsetof(CSpring, constant) == 64 &&
              offsetof(CSpring, rest_len) == 72 && SSF_NO_COMPRESSION == 2 &&
              SSF_NO_TENSION == 4);
extern "C" bool ODESpringForce(CSpring *tmps, F64 d, F64 *scale);

extern "C" void ODECalcSprings(CMathODE &ode)
{
  for (auto *tmps = ode.next_spring; tmps != SpringHead(ode);
       tmps = tmps->next) {
    if (tmps->flags & SSF_INACTIVE) {
      tmps->displacement = tmps->f = 0.0;
      continue;
    }
    auto &a = *tmps->end1->state, &b = *tmps->end2->state;
    F64 p[3], scale;
    const auto d = F64::FromBits(D3NormBits(D3SubCpp(p, &b.x, &a.x)));
    if (ODESpringForce(tmps, d, &scale)) {
      D3MulEquCpp(p, scale);
      D3AddEquCpp(&tmps->end1->DstateDt->DxDt, p);
      D3SubEquCpp(&tmps->end2->DstateDt->DxDt, p);
    }
  }
}

extern "C" F64 ODEDragFactor(F64 drag_v, F64 drag_v2, F64 drag_v3, F64 dd,
                             F64 drag_profile_factor);

extern "C" void ODECalcDrag(CMathODE &ode)
{
  if (!(ode.drag_v.bits || ode.drag_v2.bits || ode.drag_v3.bits))
    return;
  for (auto *tmpm=ode.next_mass;tmpm!=MassHead(ode);tmpm=tmpm->next) {
    if (tmpm->flags&MSF_INACTIVE || !tmpm->drag_profile_factor.bits)
      continue;
    const auto &a=*tmpm->state;
    const auto dd = F64::FromBits(D3NormSqrBits(&a.DxDt));
    if (!dd.bits)
      continue;
    const auto d = ODEDragFactor(ode.drag_v, ode.drag_v2, ode.drag_v3, dd,
                                 tmpm->drag_profile_factor);
    F64 p[3];
    D3SubEquCpp(&tmpm->DstateDt->DxDt, D3MulCpp(p, d, &a.DxDt));
  }
}

extern "C" void ODEApplyAccelerationLimit(CMathODE &ode)
{
  if (!ode.acceleration_limit.bits)
    return;
  for (auto *tmpm=ode.next_mass;tmpm!=MassHead(ode);tmpm=tmpm->next) {
    if (tmpm->flags&MSF_INACTIVE)
      continue;
    auto &a=*tmpm->DstateDt;
    const auto d = F64::FromBits(D3NormBits(&a.DxDt));
    if (ode.acceleration_limit < d)
      D3MulEquCpp(&a.DxDt, ode.acceleration_limit / d);
  }
}

constexpr uint64_t ODEF_MP_ERROR=1ull<<63;

extern "C" void ODEMPDeriveCpp(CMathODE *ode,int64_t cpu_num)
{
  CallHolyC5(ode->mp_derive,reinterpret_cast<uintptr_t>(ode),ode->mp_t.bits,
             cpu_num,reinterpret_cast<uintptr_t>(ode->mp_state),
             reinterpret_cast<uintptr_t>(ode->mp_DstateDt));
}

extern "C" void ODEMPTaskCpp(CMathODE *ode)
{
  const auto cpu_num=CurrentCPU()->num;
  const auto mask=uint64_t{1}<<cpu_num;
  for (;;) {
    while (!(__atomic_load_n(&ode->mp_not_done_flags,__ATOMIC_ACQUIRE)&mask))
      _YIELD();
    uint64_t result;
    if (ode->mp_derive && !CallHolyC2Checked(reinterpret_cast<uintptr_t>(ODEMPDeriveHC),
              reinterpret_cast<uintptr_t>(ode),cpu_num,&result))
      __atomic_fetch_or(&ode->flags,ODEF_MP_ERROR,__ATOMIC_RELEASE);
    __atomic_fetch_and(&ode->mp_not_done_flags,~mask,__ATOMIC_ACQ_REL);
  }
}

static bool ODEMPWake(CMathODE &ode)
{
  if (mp_cnt<1 || mp_cnt>64)
    return false;
  if (!ode.slave_tasks) {
    auto **tasks = reinterpret_cast<CTask **>(
        CAlloc(mp_cnt * sizeof(CTask *), CurrentTask()->data_heap));
    if (!tasks)
      return false;
    for (int64_t i=0;i<mp_cnt;i++) {
      tasks[i]=SpawnCpp(reinterpret_cast<uintptr_t>(ODEMPTaskHC),
                        reinterpret_cast<uint8_t *>(&ode),"ODE Slave",i,
                        nullptr,0,JOBF_ADD_TO_QUE);
      if (!tasks[i]) {
        while (i)
          KillCpp(tasks[--i],true,false);
        Free(tasks);
        return false;
      }
    }
    ode.slave_tasks=tasks;
  }
  for (int64_t i=0;i<mp_cnt;i++) {
    SuspendCpp(ode.slave_tasks[i],false);
    MPInt(I_WAKE,i);
  }
  return true;
}

extern "C" void ODEMPWakeCpp(CMathODE *ode)
{
  if (!ODEMPWake(*ode))
    RaiseHolyC(0x504d45444f); // ODEMP
}

extern "C" void ODEMPSleep(CMathODE &ode)
{
  if (ode.slave_tasks) {
    while (__atomic_load_n(&ode.mp_not_done_flags, __ATOMIC_ACQUIRE))
      _YIELD();
    for (int64_t i=0;i<mp_cnt;i++)
      SuspendCpp(ode.slave_tasks[i],true);
  }
}

extern "C" void ODECallMPDerivative(CMathODE &ode,F64 t,F64 *state,F64 *DstateDt)
{
  ode.mp_t=t;
  ode.mp_state=state;
  ode.mp_DstateDt=DstateDt;
  const auto mask=mp_cnt==64 ? UINT64_MAX : (uint64_t{1}<<mp_cnt)-1;
  __atomic_store_n(&ode.mp_not_done_flags,mask,__ATOMIC_RELEASE);
  do _YIELD();
  while (__atomic_load_n(&ode.mp_not_done_flags,__ATOMIC_ACQUIRE));
  if (__atomic_fetch_and(&ode.flags,~ODEF_MP_ERROR,__ATOMIC_ACQ_REL)&ODEF_MP_ERROR)
    RaiseHolyC(0x504d45444f); // ODEMP
}

extern "C" void ODECallDerivativeCpp(CMathODE *o, F64 t, F64 *state,
                                      F64 *DstateDt)
{
  auto &ode = *o;
  const auto masses =
      __atomic_load_n(&ode.flags, __ATOMIC_ACQUIRE) & ODEF_HAS_MASSES;
  if (masses) {
    ODESetMassesPtrs(ode, state, DstateDt);
    for (auto *tmpm = ode.next_mass; tmpm != MassHead(ode); tmpm = tmpm->next)
      if (!(tmpm->flags & MSF_INACTIVE)) {
        auto &p = *tmpm->DstateDt;
        const auto &a = *tmpm->state;
        // D3Zero precedes D3Copy even when state and derivative coincide.
        p.DxDt = p.DyDt = p.DzDt = 0.0;
        p.x = a.DxDt;
        p.y = a.DyDt;
        p.z = a.DzDt;
      }
    ODECalcSprings(ode);
    ODECalcDrag(ode);
  }
  if (ode.mp_derive)
    ODECallMPDerivative(ode,t,state,DstateDt);
  if (ode.derive)
    CallHolyC4(ode.derive,reinterpret_cast<uintptr_t>(&ode),t.bits,
               reinterpret_cast<uintptr_t>(state),reinterpret_cast<uintptr_t>(DstateDt));
  if (masses) {
    for (auto *tmpm = ode.next_mass; tmpm != MassHead(ode); tmpm = tmpm->next)
      if (!(tmpm->flags & MSF_INACTIVE)) {
        auto &p=*tmpm->DstateDt;
        if (tmpm->flags&MSF_FIXED)
          p={};
        else if (tmpm->mass.bits)
          D3DivEquCpp(&p.DxDt, tmpm->mass);
      }
    ODEApplyAccelerationLimit(ode);
  }
}

extern "C" void ODEAddScaled(int64_t n, F64 *dst, const F64 *state, F64 h,
                             const F64 *slope);
extern "C" void ODERK4Middle(int64_t n, F64 *yt, const F64 *state, F64 h,
                             F64 *dym, const F64 *dyt);
extern "C" void ODERK4Finish(int64_t n, F64 *state, F64 h6, const F64 *DstateDt,
                             const F64 *dyt, const F64 *dym);

extern "C" void ODEOneStepCpp(CMathODE *ode)
{
  ODECallDerivativeCpp(ode, ode->t, ode->state_internal, ode->DstateDt);
  ODEAddScaled(ode->n_internal, ode->state_internal, ode->state_internal,
               ode->h, ode->DstateDt);
  ode->t = ode->t + ode->h;
}

extern "C" void ODERK4OneStepCpp(CMathODE *ode)
{
  const auto n = ode->n_internal;
  auto *dym = ode->tmp0, *dyt = ode->tmp1, *yt = ode->tmp2;
  auto *DstateDt = ode->tmp3;
  const auto hh = 0.5 * ode->h;
  const auto h6 = ode->h / 6.0;
  const auto xh = ode->t + hh;

  // The reference writes DstateDt on the record and uses tmp3 for the slope.
  ODECallDerivativeCpp(ode, ode->t, ode->state_internal, ode->DstateDt);
  ODEAddScaled(n, yt, ode->state_internal, hh, DstateDt);
  ODECallDerivativeCpp(ode, xh, yt, dyt);
  ODEAddScaled(n, yt, ode->state_internal, hh, dyt);
  ODECallDerivativeCpp(ode, xh, yt, dym);
  ODERK4Middle(n, yt, ode->state_internal, ode->h, dym, dyt);
  ode->t = ode->t + ode->h;
  ODECallDerivativeCpp(ode, ode->t, yt, dyt);
  ODERK4Finish(n, ode->state_internal, h6, DstateDt, dyt, dym);
}

// Compiler/Lex.HC multiplies the mantissa by Pow10I64(-1). This changes
// the low bit of 0.3, 0.6 and 1.2 relative to C++ decimal literals.
constexpr F64 ODEa2 = 0.2, ODEa3 = 3 * 0.1, ODEa4 = 6 * 0.1, ODEa5 = 1.0,
              ODEa6 = 0.875;
constexpr F64 ODEb21 = 0.2, ODEb31 = 3.0 / 40.0, ODEb32 = 9.0 / 40.0;
constexpr F64 ODEb41 = 3 * 0.1, ODEb42 = -0.9, ODEb43 = 12 * 0.1;
constexpr F64 ODEb51 = -11.0 / 54.0, ODEb52 = 2.5, ODEb53 = -70.0 / 27.0,
              ODEb54 = 35.0 / 27.0;
constexpr F64 ODEb61 = 1631.0 / 55296.0, ODEb62 = 175.0 / 512.0,
              ODEb63 = 575.0 / 13824.0, ODEb64 = 44275.0 / 110592.0,
              ODEb65 = 253.0 / 4096.0;
constexpr F64 ODEc1 = 37.0 / 378.0, ODEc3 = 250.0 / 621.0,
              ODEc4 = 125.0 / 594.0, ODEc6 = 512.0 / 1771.0;
// The stock 0.25 literal uses 25*Pow10I64(-2) in both dc6 and PSHRNK.
constexpr double ode_quarter = 0x1.0000000000001p-2;
constexpr F64 ODEdc1 = 37.0 / 378.0 - 2825.0 / 27648.0,
              ODEdc3 = 250.0 / 621.0 - 18575.0 / 48384.0,
              ODEdc4 = 125.0 / 594.0 - 13525.0 / 55296.0,
              ODEdc5 = -277.0 / 14336.0, ODEdc6 = 512.0 / 1771.0 - ode_quarter;

extern "C" {
F64 ODEStageTime(F64 t, F64 a, F64 h);
using COdeStage = void(int64_t n, F64 *dst, const F64 *state, F64 h,
                       const F64 *const *slopes, const F64 *coefficients);
COdeStage ODEKarp3, ODEKarp4, ODEKarp5, ODEKarp6, ODEKarpOut, ODEKarpErr;
}

extern "C" void ODECashKarp(CMathODE &ode)
{
  static constexpr F64 b3[] = {ODEb31, ODEb32};
  static constexpr F64 b4[] = {ODEb41, ODEb42, ODEb43};
  static constexpr F64 b5[] = {ODEb51, ODEb52, ODEb53, ODEb54};
  static constexpr F64 b6[] = {ODEb61, ODEb62, ODEb63, ODEb64, ODEb65};
  static constexpr F64 c[] = {ODEc1, ODEc3, ODEc4, ODEc6};
  static constexpr F64 dc[] = {ODEdc1, ODEdc3, ODEdc4, ODEdc5, ODEdc6};
  const auto n = ode.n_internal;
  const auto h = ode.h;
  auto *state = ode.state_internal, *DstateDt = ode.DstateDt;
  auto *ak2 = ode.tmp0, *ak3 = ode.tmp1, *ak4 = ode.tmp2, *ak5 = ode.tmp3,
       *ak6 = ode.tmp4;
  auto *tmpstate = ode.tmp5, *outstate = ode.tmp6, *stateerr = ode.tmp7;

  const F64 *slopes[] = {DstateDt, ak2, ak3, ak4, ak5};
  ODEAddScaled(n, tmpstate, state, ODEb21 * h, DstateDt);
  ODECallDerivativeCpp(&ode, ODEStageTime(ode.t, ODEa2, h), tmpstate, ak2);
  ODEKarp3(n, tmpstate, state, h, slopes, b3);
  ODECallDerivativeCpp(&ode, ODEStageTime(ode.t, ODEa3, h), tmpstate, ak3);
  ODEKarp4(n, tmpstate, state, h, slopes, b4);
  ODECallDerivativeCpp(&ode, ODEStageTime(ode.t, ODEa4, h), tmpstate, ak4);
  ODEKarp5(n, tmpstate, state, h, slopes, b5);
  ODECallDerivativeCpp(&ode, ODEStageTime(ode.t, ODEa5, h), tmpstate, ak5);
  ODEKarp6(n, tmpstate, state, h, slopes, b6);
  ODECallDerivativeCpp(&ode, ODEStageTime(ode.t, ODEa6, h), tmpstate, ak6);

  const F64 *output[] = {DstateDt, ak3, ak4, ak6};
  const F64 *error[] = {DstateDt, ak3, ak4, ak5, ak6};
  ODEKarpOut(n, outstate, state, h, output, c);
  ODEKarpErr(n, stateerr, nullptr, h, error, dc);
}

constexpr F64 SAFETY = 0.9, PGROW = -0.2, PSHRNK = -ode_quarter,
              ERRCON = 189 * 1e-6;

extern "C" F64 ODEMaxError(int64_t n, const F64 *stateerr, const F64 *scale);
extern "C" F64 ODEGrow(F64 h, F64 safety, F64 power);

extern "C" void ODERK5OneStepCpp(CMathODE *o)
{
  auto &ode = *o;
  auto *tmpstate = ode.tmp6, *stateerr = ode.tmp7;
  F64 errmax;
  for (;;) {
    ode.h = Clamp(ode.h, ode.h_min, ode.h_max);
    ODECashKarp(ode);
    errmax = ODEMaxError(ode.n_internal, stateerr, ode.state_scale);
    errmax = errmax / ode.tolerance_internal;
    if (errmax <= 1.0 || ode.h.bits == ode.h_min.bits)
      break;
    const auto tmp = ode.h * SAFETY * Pow(errmax, PSHRNK);
    const auto shrink = 0.1 * ode.h;
    ode.h = tmp < shrink ? shrink : tmp;
  }
  ode.t = ode.t + ode.h;
  ode.h = ERRCON < errmax ? ODEGrow(ode.h, SAFETY, Pow(errmax, PGROW))
                          : ode.h * 5.0;
  ode.h = Clamp(ode.h, ode.h_min, ode.h_max);
  MemCpy(ode.state_internal, tmpstate, ode.n_internal * sizeof(F64));
}

extern "C" void ODEStateScale(int64_t n, F64 *scale, const F64 *state,
                              const F64 *DstateDt, F64 h, F64 tolerance);
extern "C" void ODEInterpolate(int64_t n, F64 *state, const F64 *initial,
                               F64 interpolation);

extern "C" void ODEAdvanceCpp(CMathODE *ode,F64 t_desired,F64 timeout_time)
{
  const auto t_initial=ode->t;
  if (ode->mp_derive)
    ODEMPWakeCpp(ode);
  ODEState2InternalCpp(ode);
  MemCpy(ode->initial_state,ode->state_internal,ode->n_internal*sizeof(F64));
  bool timed_out=false;
  while (ode->t<t_desired) {
    ode->h_max=t_desired-ode->t;
    ODECallDerivativeCpp(ode,ode->t,ode->state_internal,ode->DstateDt);
    ODEStateScale(ode->n_internal, ode->state_scale, ode->state_internal,
                  ode->DstateDt, ode->h, ode->tolerance_internal);
    ODERK5OneStepCpp(ode);
    if (timeout_time<TS()) {
      ode->base_t=ode->base_t+t_desired-ode->t;
      timed_out=true;
      break;
    }
  }
  if (!timed_out && ode->t!=t_desired) {
    auto interpolation=ode->t-t_initial;
    if (interpolation.bits) {
      interpolation=(t_desired-t_initial)/interpolation;
      if (interpolation!=1.0)
        ODEInterpolate(ode->n_internal, ode->state_internal, ode->initial_state,
                       interpolation);
    }
    ode->t=t_desired;
  }
  ODEInternal2State(*ode);
  ODECallDerivativeCpp(ode,ode->t,ode->state_internal,ode->DstateDt);
}

extern "C" void ODEsUpdateCpp(CTask *task)
{
  auto *head=reinterpret_cast<CMathODE *>(&task->next_ode);
  if (task->next_ode==head) {
    const uint64_t zero=0;
    MemCpy(&task->last_ode_time,&zero,sizeof(zero));
    return;
  }
  if (task->win_inhibit&WIF_SELF_ODE)
    return;

  const auto start_time=TS();
  uint64_t last_bits;
  MemCpy(&last_bits,&task->last_ode_time,sizeof(last_bits));
  const auto frame=1.0/F64::FromBits(winmgr.fps);
  const auto factor=*ode_alloced_factor_ptr;
  const auto timeout_time=start_time+(F64::FromBits(last_bits)/frame+0.1)/
      (F64::FromBits(winmgr.last_ode_time)/frame+0.1)*factor*frame;
  for (auto *ode=task->next_ode;ode!=head;) {
    const auto t_initial=ode->t;
    auto d=TS();
    if (!(__atomic_load_n(&ode->flags,__ATOMIC_ACQUIRE)&ODEF_STARTED)) {
      ode->base_t=d;
      __atomic_fetch_or(&ode->flags,ODEF_STARTED,__ATOMIC_ACQ_REL);
    }
    d=d-(ode->base_t+t_initial);
    const auto t_desired = ODEStageTime(t_initial, ode->t_scale, d);
    bool okay=true,busy=false;
    if (__atomic_load_n(&ode->flags,__ATOMIC_ACQUIRE)&ODEF_PAUSED)
      ode->base_t=ode->base_t+t_desired-ode->t;
    else {
      const auto flags=__atomic_fetch_or(&ode->flags,ODEF_BUSY,__ATOMIC_ACQ_REL);
      busy=true;
      if (flags&ODEF_PAUSED)
        ode->base_t=ode->base_t+t_desired-ode->t;
      else if (ode->derive || ode->mp_derive) {
        uint64_t result;
        okay=CallHolyC3Checked(reinterpret_cast<uintptr_t>(ODEAdvanceHC),
                 reinterpret_cast<uintptr_t>(ode),t_desired.bits,timeout_time.bits,&result);
        ODEMPSleep(*ode);
      }
    }
    ode->base_t=ode->base_t+(1.0-ode->t_scale)*d;
    auto *next=ode->next;
    if (busy)
      __atomic_fetch_and(&ode->flags,~ODEF_BUSY,__ATOMIC_RELEASE);
    if (!okay)
      RethrowHolyC();
    ode=next;
  }

  const auto d=(TS()-start_time)/(timeout_time-start_time)-0.75;
  for (auto *ode=task->next_ode;ode!=head;ode=ode->next)
    if (!(__atomic_load_n(&ode->flags,__ATOMIC_ACQUIRE)&ODEF_PAUSED) && ode->derive) {
      if (ode->min_tolerance!=ode->max_tolerance)
        ode->tolerance_internal=ode->tolerance_internal*Pow(0.0<d ? F64(10.0) : F64(2.0),d);
      ode->tolerance_internal=Clamp(ode->tolerance_internal,ode->min_tolerance,ode->max_tolerance);
    }
  const auto elapsed=TS()-start_time;
  MemCpy(&task->last_ode_time,&elapsed.bits,sizeof(elapsed.bits));
  winmgr.ode_time=F64AddBits(winmgr.ode_time,elapsed.bits);
}

extern "C" void LowPass1HC(), ODERstPtrsHC(), ODENewHC();
extern "C" void ODEPauseHC(), ODEDelHC(), ODESizeHC();
extern "C" void ODESetMassesPtrsHC(), ODEState2InternalHC(), ODEInternal2StateHC();
extern "C" void ODERenumHC(), MassFindHC(), SpringFindHC();
extern "C" void MassOrSpringFindHC(), MassFindNumHC(), ODERstInactiveHC();
extern "C" void ODECalcSpringsHC(), ODECalcDragHC(), ODEApplyAccelerationLimitHC();
extern "C" void ODEMPWakeHC(), ODEMPSleepHC(), ODECallMPDerivativeHC();
extern "C" void ODECallDerivativeHC(), ODEOneStepHC(), ODERK4OneStepHC();
extern "C" void ODECashKarpHC(), ODERK5OneStepHC();

const CAdamAdapter adam_ode_adapters[28]{
    {"LowPass1", 4, LowPass1HC},
    {"ODERstPtrs", 1, ODERstPtrsHC},
    {"ODENew", 3, ODENewHC},
    {"ODEPause", 2, ODEPauseHC},
    {"ODEDel", 1, ODEDelHC},
    {"ODESize", 1, ODESizeHC},
    {"ODESetMassesPtrs", 3, ODESetMassesPtrsHC},
    {"ODEState2Internal", 1, ODEState2InternalHC},
    {"ODEInternal2State", 1, ODEInternal2StateHC},
    {"ODERenum", 1, ODERenumHC},
    {"MassFind", 4, MassFindHC},
    {"SpringFind", 4, SpringFindHC},
    {"MassOrSpringFind", 6, MassOrSpringFindHC},
    {"MassFindNum", 2, MassFindNumHC},
    {"ODERstInactive", 1, ODERstInactiveHC},
    {"ODECalcSprings", 1, ODECalcSpringsHC},
    {"ODECalcDrag", 1, ODECalcDragHC},
    {"ODEApplyAccelerationLimit", 1, ODEApplyAccelerationLimitHC},
    {"ODEMPTask", 1, ODEMPTaskHC},
    {"ODEMPWake", 1, ODEMPWakeHC},
    {"ODEMPSleep", 1, ODEMPSleepHC},
    {"ODECallMPDerivative", 4, ODECallMPDerivativeHC},
    {"ODECallDerivative", 4, ODECallDerivativeHC},
    {"ODEOneStep", 1, ODEOneStepHC},
    {"ODERK4OneStep", 1, ODERK4OneStepHC},
    {"ODECashKarp", 1, ODECashKarpHC},
    {"ODERK5OneStep", 1, ODERK5OneStepHC},
    {"ODEsUpdate", 1, ODEsUpdateHC}};
