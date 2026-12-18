// Terry A. Davis's Kernel/KTask.HC, MultiProc.HC, Sched.HC and KLoad.HC.
// Run the scheduler transfers and private imports in a disposable child.
I64 tb[24],tb_addr[7],tb_swaps,tb_num;

Bool TBGlobal(U8 *name,I64 addr,U8 *idx,Bool pub)
{
  CHashGlblVar *v=HashFind(name,Fs->hash_table,HTT_GLBL_VAR);
  return v && v->data_addr==addr && v->size==8 &&
        !!(v->type&HTF_PUBLIC)==pub && v->idx && !StrCmp(v->idx,idx) &&
        v->flags==GVF_ALIAS && !v->import_name;
}

Bool TBFlags(U8 *name,I64 flags)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  return f && f->flags==flags && !f->import_name;
}

U0 TBImports()
{
  CHashImport *a=CAlloc(sizeof(CHashImport)),*b=CAlloc(sizeof(CHashImport));
  CHashExport *e=CAlloc(sizeof(CHashExport));
  U8 buf[80],raw[96],*p=raw;
  I64 i,base=buf,value=0x7654321089ABCDEF;
  MemSet(buf,0x5A,sizeof(buf));
  MemSet(raw,0,sizeof(raw));
  e->str=StrNew("TBValue");
  e->type=HTT_EXPORT_SYS_SYM|HTF_IMM;
  e->val=value;
  a->str=StrNew(e->str);
  b->str=StrNew(e->str);
  a->type=b->type=HTT_IMPORT_SYS_SYM;
  a->module_base=b->module_base=buf;
  a->module_header_entry=p;
  *p=IET_IMM_I64;
  StrCpy(p+5,e->str);
  p+=6+StrLen(e->str);
  for (i=IET_REL_I8;i<=IET_IMM_I64;i++) {
    *p=i;
    p[1]=9+(i-IET_REL_I8)*8;
    p+=6;
  }
  *p=IET_IMM_U8;
  p[1]=73;
  StrCpy(p+5,"Other");
  p+=12;
  b->module_header_entry=p;
  *p=IET_IMM_U32;
  p[1]=76;
  StrCpy(p+5,e->str);
  HashAdd(a,Fs->hash_table);
  HashAdd(b,Fs->hash_table);
  HashAdd(e,Fs->hash_table);
  SysSymImportsResolve(e->str);
  tb[12]=a->type==HTT_INVALID && b->type==HTT_INVALID &&
         !HashSingleTableFind(e->str,Fs->hash_table,HTT_IMPORT_SYS_SYM);
  tb[13]=buf[0](I64)==value && buf[17]==value.u8[0] &&
         buf[33](U16)==value.u16[0] && buf[49](U32)==value.u32[0] &&
         buf[65](I64)==value && buf[73]==0x5A && buf[76](U32)==value.u32[0];
  value-=base;
  tb[14]=buf[9]==((value-10)&255) && buf[25](U16)==((value-27)&65535);
  tb[15]=buf[41](U32)==((value-45)&0xFFFFFFFF) && buf[57](I64)==value-65;
}

U0 TBRestored()
{
  tb[10]=Fs->swap_cnter>tb_swaps && Fs->task_num==tb_num;
  CLI
  LBts(&Fs->task_flags,TASKf_KILL_TASK);
  TaskEndNow;
  tb[10]=0;
}

U0 TBChild(U8 *)
{
  TBImports;
  InputFilterTask;
  tb[9]=Bt(&Fs->task_flags,TASKf_INPUT_FILTER_TASK) &&
        !Bt(&Fs->task_flags,TASKf_FILTER_INPUT);
  CLI
  tb_swaps=Fs->swap_cnter;
  Fs->rip=&TBRestored;
  TaskContextRestore;
  tb[9]=0;
}

U0 TaskBindingsRun()
{
  CTask *task;
  CHashGlblVar *v;
  I64 deadline=cnts.jiffies+JIFFY_FREQ*4;
  tb_addr[0]=&sys_num_spawned_tasks;
  tb_addr[1]=&mp_cnt_initial;
  tb_addr[2]=&mp_cnt_lock;
  tb_addr[3]=&TaskContextRestore;
  tb_addr[4]=&TaskEndNow;
  tb_addr[5]=&InputFilterTask;
  tb_addr[6]=&SysSymImportsResolve;
  tb[0]=TBGlobal("sys_num_spawned_tasks",tb_addr[0],"Task",TRUE);
  tb[1]=TBGlobal("mp_cnt_initial",tb_addr[1],"MultiCore",FALSE);
  tb[2]=TBGlobal("mp_cnt_lock",tb_addr[2],"MultiCore",FALSE);
  tb[3]=TCEntry("TaskContextRestore",tb_addr[3],0,"Task",FALSE);
  tb[4]=TCEntry("TaskEndNow",tb_addr[4],0,"Task",FALSE);
  tb[5]=TCEntry("InputFilterTask",tb_addr[5],0,"Messages",FALSE);
  tb[6]=TCEntry("SysSymImportsResolve",tb_addr[6],2,"Hash/System",FALSE);
  tb[7]=mp_cnt_initial==mp_cnt && Bt(&mp_cnt_lock,0);
  tb[16]=TBGlobal("mp_cnt",&mp_cnt,"MultiCore",TRUE);
  tb[17]=TBGlobal("cpu_structs",&cpu_structs,"MultiCore",TRUE);
  tb[18]=TBGlobal("adam_task",&adam_task,"Task",TRUE);
  v=HashFind("sys_semas",Fs->hash_table,HTT_GLBL_VAR);
  tb[19]=v && v->flags==(GVF_ALIAS|GVF_ARRAY) && !v->import_name &&
         !(v->type&HTF_PUBLIC) && v->data_addr==sys_semas &&
         v->idx && !StrCmp(v->idx,"MultiCore");
  tb[20]=TBFlags("TaskContextRestore",1<<Ff__EXTERN);
  tb[21]=TBFlags("TaskEndNow",1<<Ff__EXTERN);
  tb[22]=TBFlags("InputFilterTask",0);
  tb[23]=TBFlags("SysSymImportsResolve",1<<Ff_RET1);
  PUSHFD
  CLI
  tb_num=sys_num_spawned_tasks;
  task=Spawn(&TBChild,,"Task bindings",,Fs);
  tb[8]=task && task->task_num==tb_num && sys_num_spawned_tasks==tb_num+1;
  POPFD
  while (TaskValidate(task) && cnts.jiffies<deadline)
    Yield;
  tb[11]=!TaskValidate(task) && sys_num_spawned_tasks>tb_num;
  "TBRESULT %X %X %X\n",tb,tb_addr,&mp_cnt;
}
