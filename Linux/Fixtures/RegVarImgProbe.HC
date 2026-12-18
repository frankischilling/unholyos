// Exercises Terry A. Davis's UpdateRegVarImg and ClassRep2 in Adam/ADbg.HC.
extern class CReportForward;

U0 RegVarImgProbe()
{
  CHashFun fun,*fn=HashFind("UpdateRegVarImg",Fs->hash_table,HTT_FUN);
  CHashClass types[6];
  CTask *task=CAlloc(sizeof(CTask));
  CMemberLst vars[17],*ml;
  CDoc *doc=DocNew;
  U8 img[160],expected[160],*save;
  I64 i,n,value,checks=0;

  if (fn && fn->arg_cnt==3 && fn->exe_addr==&UpdateRegVarImg &&
      !(fn->type&HTF_PUBLIC) && !StrCmp(fn->idx,"Debugging/Dump") &&
      StrMatch("ADbg.HC.Z,205",fn->src_link))
    checks|=1;
  MemSet(&fun,0,sizeof(fun));
  MemSet(vars,0,sizeof(vars));
  MemSet(types,0,sizeof(types));
  MemSet(img,0xA5,sizeof(img));
  MemSet(expected,0xA5,sizeof(expected));
  UpdateRegVarImg(&fun,img+80,task);
  if (!MemCmp(img,expected,sizeof(img)))
    checks|=2;
  for (i=0;i<4;i++)
    types[i].size=1<<i;
  types[4].fwd_class=&types[5];
  types[5].fwd_class=&types[1];
  for (i=0;i<16;i++) {
    ml=&vars[i];
    ml->next=&vars[i+1];
    ml->reg=i;
    ml->offset=i*8-64;
    ml->member_class=&types[i&3];
    if (i==5)
      ml->member_class=&types[4];
    value=0x7766554433221100+i;
    *TaskRegAddr(task,i)=value;
    n=1<<(i&3);
    MemCpy(expected+80+ml->offset,&value,n);
  }
  vars[16].reg=REG_NONE;
  vars[16].offset=64;
  vars[16].member_class=&types[3];
  fun.member_lst_and_root=vars;
  UpdateRegVarImg(&fun,img+80,task);
  if (!MemCmp(img,expected,80))
    checks|=4;
  if (!MemCmp(img+80,expected+80,80))
    checks|=8;
  if (ClassRep2(doc,img,"CReportForward",0,2,FALSE)) {
    save=DocSave(doc);
    if (StrMatch("CReportForward",save))
      checks|=16;
    Free(save);
  }
  DocClear(doc);
  if (!ClassRep2(doc,img,"CReportMissing",0,2,FALSE) &&
      ClassRep2(doc,img,"CReportMissing",2,2,FALSE)) {
    save=DocSave(doc);
    if (StrMatch("Class Not Found.",save))
      checks|=32;
    Free(save);
  }
  DocDel(doc);
  Free(task);
  "Register image %X DONE\n",checks;
}

RegVarImgProbe;
