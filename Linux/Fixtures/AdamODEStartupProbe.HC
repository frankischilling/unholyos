Bool AdamODESource(U8 *addr)
{
  U8 *path=SrcFileName(addr,64);
  Bool res=path && StrMatch("/Adam/AMathODE.HC",path);
  Free(path);
  return res;
}

Bool AdamODEFrameBudget()
{
  I64 i;
  F64 saved=ode_alloced_factor;
  Bool res;
  ode_alloced_factor=0.125;
  for (i=0;i<300 && ode_alloced_factor==0.125;i++)
    Sleep(10);
  res=ode_alloced_factor>0.125 && ode_alloced_factor<=0.8;
  ode_alloced_factor=saved;
  return res;
}

"Adam ODE %d %d %d DONE\n",AdamODESource(&ODENew),
                           AdamODESource(&ODEsUpdate),AdamODEFrameBudget;
