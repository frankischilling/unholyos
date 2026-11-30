#include "../Adam/AMathODE.hpp"
#include "../Kernel/KernelB.hpp"
#include "CompilerB.hpp"
#include "RuntimeHeaders.hpp"

bool CmpODERecords(CHashTable *table,CHashClass *task)
{
  auto *order=CmpKernelClass(table,"COrder2D3",sizeof(COrder2D3));
  auto *mass=CmpKernelClass(table,"CMass",sizeof(CMass));
  auto *spring=CmpKernelClass(table,"CSpring",sizeof(CSpring));
  auto *ode=CmpKernelClass(table,"CMathODE",sizeof(CMathODE));
  auto *u0=FindType("U0",table);
  auto *u32=FindType("U32",table);
  auto *i64=FindType("I64",table);
  auto *f64=FindType("F64",table);
  if (!order || !mass || !spring || !ode || !task || !u0 || !u32 || !i64 || !f64)
    return false;

#define FIELD(cls,type,member,field_type) {cls,#member,field_type,offsetof(type,member)}
  const struct {
    CHashClass *cls;
    const char *name;
    CHashClass *type;
    size_t offset;
  } fields[]{
      FIELD(order,COrder2D3,x,f64),FIELD(order,COrder2D3,y,f64),FIELD(order,COrder2D3,z,f64),
      FIELD(order,COrder2D3,DxDt,f64),FIELD(order,COrder2D3,DyDt,f64),FIELD(order,COrder2D3,DzDt,f64),
      FIELD(mass,CMass,next,mass+1),FIELD(mass,CMass,last,mass+1),
      FIELD(mass,CMass,state,order+1),FIELD(mass,CMass,DstateDt,order+1),
      {mass,"start",u0,offsetof(CMass,flags)},
      FIELD(mass,CMass,flags,u32),FIELD(mass,CMass,num,u32),
      FIELD(mass,CMass,mass,f64),FIELD(mass,CMass,drag_profile_factor,f64),
      {mass,"saved_state",u0,offsetof(CMass,saved_state)},
      {mass,"x",f64,offsetof(CMass,saved_state)+offsetof(COrder2D3,x)},
      {mass,"y",f64,offsetof(CMass,saved_state)+offsetof(COrder2D3,y)},
      {mass,"z",f64,offsetof(CMass,saved_state)+offsetof(COrder2D3,z)},
      {mass,"DxDt",f64,offsetof(CMass,saved_state)+offsetof(COrder2D3,DxDt)},
      {mass,"DyDt",f64,offsetof(CMass,saved_state)+offsetof(COrder2D3,DyDt)},
      {mass,"DzDt",f64,offsetof(CMass,saved_state)+offsetof(COrder2D3,DzDt)},
      {mass,"end",u0,sizeof(CMass)},
      FIELD(spring,CSpring,next,spring+1),FIELD(spring,CSpring,last,spring+1),
      FIELD(spring,CSpring,end1,mass+1),FIELD(spring,CSpring,end2,mass+1),
      FIELD(spring,CSpring,f,f64),FIELD(spring,CSpring,displacement,f64),
      {spring,"start",u0,offsetof(CSpring,flags)},
      FIELD(spring,CSpring,flags,u32),FIELD(spring,CSpring,num,u32),
      FIELD(spring,CSpring,end1_num,u32),FIELD(spring,CSpring,end2_num,u32),
      {spring,"const",f64,offsetof(CSpring,constant)},FIELD(spring,CSpring,rest_len,f64),
      {spring,"end",u0,sizeof(CSpring)},
      FIELD(ode,CMathODE,next,ode+1),FIELD(ode,CMathODE,last,ode+1),
      FIELD(ode,CMathODE,flags,i64),FIELD(ode,CMathODE,n,i64),FIELD(ode,CMathODE,n_internal,i64),
      FIELD(ode,CMathODE,next_mass,mass+1),FIELD(ode,CMathODE,last_mass,mass+1),
      FIELD(ode,CMathODE,next_spring,spring+1),FIELD(ode,CMathODE,last_spring,spring+1),
      FIELD(ode,CMathODE,drag_v,f64),FIELD(ode,CMathODE,drag_v2,f64),FIELD(ode,CMathODE,drag_v3,f64),
      FIELD(ode,CMathODE,acceleration_limit,f64),FIELD(ode,CMathODE,base_t,f64),
      FIELD(ode,CMathODE,t,f64),FIELD(ode,CMathODE,t_scale,f64),FIELD(ode,CMathODE,h,f64),
      FIELD(ode,CMathODE,h_min,f64),FIELD(ode,CMathODE,h_max,f64),
      FIELD(ode,CMathODE,min_tolerance,f64),FIELD(ode,CMathODE,max_tolerance,f64),
      FIELD(ode,CMathODE,tolerance_internal,f64),FIELD(ode,CMathODE,array_base,f64+1),
      FIELD(ode,CMathODE,state,f64+1),FIELD(ode,CMathODE,state_internal,f64+1),
      FIELD(ode,CMathODE,DstateDt,f64+1),FIELD(ode,CMathODE,state_scale,f64+1),
      FIELD(ode,CMathODE,initial_state,f64+1),FIELD(ode,CMathODE,tmp0,f64+1),
      FIELD(ode,CMathODE,tmp1,f64+1),FIELD(ode,CMathODE,tmp2,f64+1),
      FIELD(ode,CMathODE,tmp3,f64+1),FIELD(ode,CMathODE,tmp4,f64+1),
      FIELD(ode,CMathODE,tmp5,f64+1),FIELD(ode,CMathODE,tmp6,f64+1),FIELD(ode,CMathODE,tmp7,f64+1),
      FIELD(ode,CMathODE,mem_task,task+1),FIELD(ode,CMathODE,win_task,task+1),
      FIELD(ode,CMathODE,slave_tasks,task+2),FIELD(ode,CMathODE,mp_not_done_flags,i64),
      FIELD(ode,CMathODE,mp_t,f64),FIELD(ode,CMathODE,mp_state,f64+1),
      FIELD(ode,CMathODE,mp_DstateDt,f64+1),FIELD(ode,CMathODE,user_data,i64),
      FIELD(task,CTask,next_ode,ode+1),FIELD(task,CTask,last_ode,ode+1),
  };
#undef FIELD
  auto *heap=CurrentTask()->data_heap;
  for (const auto &field:fields) {
    auto *name=StrNew(field.name,heap);
    if (!name || !MemberAdd(*field.cls,name,*field.type,field.offset)) {
      Free(name);
      return false;
    }
  }
  const char *args[]{"o","t","state","DstateDt"};
  CHashClass *types[]{ode+1,f64,f64+1,f64+1};
  const char *mp_args[]{"o","t","cpu_num","state","DstateDt"};
  CHashClass *mp_types[]{ode+1,f64,i64,f64+1,f64+1};
  auto *factor=reinterpret_cast<void *>(CmpSysExport("ode_alloced_factor"));
  return CmpKernelCallback(table,*ode,"derive",offsetof(CMathODE,derive),*u0,4,args,types) &&
         CmpKernelCallback(table,*ode,"mp_derive",offsetof(CMathODE,mp_derive),*u0,5,mp_args,mp_types) &&
         factor && CmpKernelGlobal(table,"ode_alloced_factor",f64,factor);
}
