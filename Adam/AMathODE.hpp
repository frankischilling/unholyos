#pragma once

#include "../Kernel/KernelA.hpp"
#include <bit>

struct COdeF64
{
  uint64_t bits;
  constexpr COdeF64() = default;
  consteval COdeF64(double value) : bits(std::bit_cast<uint64_t>(value)) {}
  static constexpr COdeF64 FromBits(uint64_t bits)
  {
    COdeF64 value{};
    value.bits = bits;
    return value;
  }
};

struct [[gnu::may_alias]] COrder2D3
{
  COdeF64 x,y,z,DxDt,DyDt,DzDt;
};

constexpr uint32_t MSF_INACTIVE=1, MSF_FIXED=2;
struct CMass
{
  CMass *next,*last;
  COrder2D3 *state,*DstateDt;
  uint32_t flags,num;
  COdeF64 mass,drag_profile_factor;
  COrder2D3 saved_state;
};

constexpr uint32_t SSF_INACTIVE=1, SSF_NO_COMPRESSION=2, SSF_NO_TENSION=4;
struct CSpring
{
  CSpring *next,*last;
  CMass *end1,*end2;
  COdeF64 f,displacement;
  uint32_t flags,num,end1_num,end2_num;
  COdeF64 constant,rest_len;
};

constexpr uint64_t ODEF_HAS_MASSES=1, ODEF_PAUSED=2, ODEF_STARTED=4, ODEF_BUSY=8;
struct CMathODE
{
  CMathODE *next,*last;
  uint64_t flags;
  int64_t n,n_internal;
  CMass *next_mass,*last_mass;
  CSpring *next_spring,*last_spring;
  COdeF64 drag_v,drag_v2,drag_v3,acceleration_limit;
  COdeF64 base_t,t,t_scale,h,h_min,h_max;
  COdeF64 min_tolerance,max_tolerance,tolerance_internal;
  COdeF64 *array_base,*state,*state_internal,*DstateDt,*state_scale,
          *initial_state,*tmp0,*tmp1,*tmp2,*tmp3,*tmp4,*tmp5,*tmp6,*tmp7;
  CTask *mem_task,*win_task;
  uintptr_t derive,mp_derive;
  CTask **slave_tasks;
  uint64_t mp_not_done_flags;
  COdeF64 mp_t,*mp_state,*mp_DstateDt;
  int64_t user_data;
};

static_assert(sizeof(COdeF64)==8 && sizeof(COrder2D3)==48 &&
              offsetof(COrder2D3,DxDt)==24 && offsetof(COrder2D3,DzDt)==40);
static_assert(sizeof(CMass)==104 && offsetof(CMass,flags)==32 &&
              offsetof(CMass,mass)==40 && offsetof(CMass,saved_state)==56);
static_assert(sizeof(CSpring)==80 && offsetof(CSpring,f)==32 &&
              offsetof(CSpring,flags)==48 && offsetof(CSpring,constant)==64);
static_assert(sizeof(CMathODE)==368 && offsetof(CMathODE,next_mass)==40 &&
              offsetof(CMathODE,drag_v)==72 && offsetof(CMathODE,t)==112 &&
              offsetof(CMathODE,array_base)==176 && offsetof(CMathODE,DstateDt)==200 &&
              offsetof(CMathODE,tmp7)==280 && offsetof(CMathODE,derive)==304 &&
              offsetof(CMathODE,mp_not_done_flags)==328 && offsetof(CMathODE,user_data)==360);
static_assert(offsetof(CMathODE, n_internal) == 32 &&
              offsetof(CMathODE, h) == 128 &&
              offsetof(CMathODE, state_internal) == 192 &&
              offsetof(CMathODE, state_scale) == 208 &&
              offsetof(CMathODE, tmp0) == 224 &&
              offsetof(CMathODE, tmp3) == 248 &&
              offsetof(CMathODE, tmp6) == 272);

extern "C" uint64_t LowPass1Cpp(uint64_t a,uint64_t y0,uint64_t y,uint64_t dt);
extern "C" void ODEsUpdateHC();
extern uintptr_t ode_update;
extern COdeF64 *ode_alloced_factor_ptr;
