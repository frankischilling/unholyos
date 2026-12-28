// Terry A. Davis's KTask.HC and AsmInit.HC link each task's definitions
// to its parent. CmpCtrlNew starts with all four tables in that task.
class CTaskTypeBase
{
  I64 a;
};

class CTaskTypeWatch
{
  CHashTable *parent,*child;
  CHashClass *integer,*internal,*base,*derived;
  I64 child_flags,grand_flags,child_size,total_size;
};

I64 TaskTypeFlags(CTaskTypeWatch *w,CHashTable *parent)
{
  I64 bits=0;
  CHashTable *t=Fs->hash_table;
  CCmpCtrl *cc=CmpCtrlNew("I64",CCF_DONT_FREE_BUF);
  if (t->next==parent) bits|=1;
  if (cc->htc.hash_table_lst==t && cc->htc.local_hash_table==t &&
      cc->htc.glbl_hash_table==t && cc->htc.define_hash_table==t &&
      cc->htc.hash_mask==HTG_TYPE_MASK-HTT_IMPORT_SYS_SYM) bits|=2;
  if (Lex(cc)==TK_IDENT && cc->hash_entry==w->integer) bits|=4;
  CmpCtrlDel(cc);
  if (!HashSingleTableFind("I64",t,HTT_CLASS) &&
      HashFind("I64",t,HTT_CLASS)==w->integer && w->integer->size==8)
    bits|=8;
  if (!HashSingleTableFind("I64i",t,HTT_INTERNAL_TYPE) &&
      HashFind("I64i",t,HTT_INTERNAL_TYPE)==w->internal &&
      w->internal==cmp.internal_types[RT_I64] &&
      w->internal==HashSingleTableFind("I64i",cmp.asm_hash,HTT_INTERNAL_TYPE))
    bits|=16;
  if (w->base && HashFind("CTaskTypeBase",t,HTT_CLASS)==w->base &&
      !HashSingleTableFind("CTaskTypeBase",t,HTT_CLASS)) bits|=32;
  if (HashFind("CTask",t,HTT_CLASS)==HashFind("CTask",parent,HTT_CLASS) &&
      !HashSingleTableFind("CTask",t,HTT_CLASS)) bits|=64;
  return bits;
}

U0 TaskTypeGrandchild(CTaskTypeWatch *w)
{
  w->grand_flags=TaskTypeFlags(w,w->child);
  w->total_size=ExePutS("sizeof(CTaskTypeBase)+sizeof(CTaskTypeChild);");
  if (w->derived && HashFind("CTaskTypeChild",Fs->hash_table,HTT_CLASS)==w->derived &&
      !HashSingleTableFind("CTaskTypeChild",Fs->hash_table,HTT_CLASS) &&
      TaskTypeFlags(w,w->child)==127)
    w->grand_flags|=128;
}

U0 TaskTypeChild(CTaskTypeWatch *w)
{
  CTask *task;
  w->child=Fs->hash_table;
  w->child_flags=TaskTypeFlags(w,w->parent);
  w->child_size=ExePutS("class CTaskTypeChild:CTaskTypeBase{U16 other;};"
                        "sizeof(CTaskTypeChild);");
  w->derived=HashSingleTableFind("CTaskTypeChild",Fs->hash_table,HTT_CLASS);
  if (w->derived)
    if (w->derived->base_class==w->base && w->derived->size==10 &&
        !HashSingleTableFind("CTaskTypeChild",w->parent,HTT_CLASS))
      w->child_flags|=128;
  task=Spawn(&TaskTypeGrandchild,w,"Type grandchild",-1,Fs);
  if (task) DeathWait(&task);
  if (TaskTypeFlags(w,w->parent)==127) w->child_flags|=256;
}

// A private compiler can start with just AsmHashLoad's names. None of
// these four operations should add the kernel headers to that table.
class CTaskPrivateTypes
{
  I64 which,res,flags;
};

U0 TaskPrivateExpr(CTaskPrivateTypes *w)
{
  CHashTable *t=Fs->hash_table,*parent=t->next;
  CMenu *menu;
  CDoc *doc;
  Bool input;
  if (w->which==1) {
    doc=DocNew;
    DocPrint(doc,"11*3;");
  }
  t->next=cmp.asm_hash;
  try {
    switch (w->which) {
      case 0:
        menu=MenuNew("Tree{Go(1,14+9,90);}");
        if (menu) {
          if (menu->sub)
            if (menu->sub->sub)
              w->res=menu->sub->sub->arg1;
          MenuDel(menu);
        }
        break;
      case 1: w->res=ExeDoc(doc); break;
      case 2:
        input=LBts(&Fs->task_flags,TASKf_INPUT_FILTER_TASK);
        InStr("20+23;");
        w->res=Fs->answer;
        LBEqu(&Fs->task_flags,TASKf_INPUT_FILTER_TASK,input);
        break;
      case 3: w->res=ExePutS("40+13;"); break;
    }
    if (t->next==cmp.asm_hash) w->flags|=1;
    if (!HashFind("I64",t,HTT_CLASS)) w->flags|=2;
    if (!HashFind("CTask",t,HTT_CLASS)) w->flags|=4;
    if (!HashFind("Print",t,HTT_FUN)) w->flags|=8;
    if (HashFind("I64i",t,HTT_INTERNAL_TYPE)==cmp.internal_types[RT_I64])
      w->flags|=16;
  } catch
    Fs->catch_except=TRUE;
  t->next=parent;
}

U0 TaskTypes()
{
  CTaskTypeWatch w;
  CTaskPrivateTypes key;
  CTask *task;
  I64 i,mask=0;
  MemSet(&w,0,sizeof(w));
  w.parent=Fs->hash_table;
  w.integer=HashFind("I64",w.parent,HTT_CLASS);
  w.internal=HashFind("I64i",w.parent,HTT_INTERNAL_TYPE);
  w.base=HashSingleTableFind("CTaskTypeBase",w.parent,HTT_CLASS);
  task=Spawn(&TaskTypeChild,&w,"Type child",-1,Fs);
  if (task) DeathWait(&task);
  if (!HashFind("CTaskTypeChild",w.parent,HTT_CLASS))
    mask|=16;
  for (i=0;i<4;i++) {
    MemSet(&key,0,sizeof(key));
    key.which=i;
    task=Spawn(&TaskPrivateExpr,&key,"Private types",-1,Fs);
    if (task) DeathWait(&task);
    if (key.res==23+10*i && key.flags==31)
      Bts(&mask,i);
  }
  "Task types %X %X %d %d %X DONE\n",w.child_flags,w.grand_flags,
    w.child_size,w.total_size,mask;
}

TaskTypes;
