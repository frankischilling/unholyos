// Member records and trees from Terry A. Davis's Compiler/LexLib.HC.
#ifaot
import CMemberLst *MemberLstNew(I64 _reg);
import U0 MemberAdd(CCmpCtrl *cc,CMemberLst *tmpm,CHashClass *tmpc,I64 mode);
import Bool MemberLstCmp(CMemberLst *tmpm1,CMemberLst *tmpm2,I64 cnt=I64_MAX);
import I64 MemberLstSize(CHashClass *tmpc);
#else
extern CMemberLst *MemberLstNew(I64 _reg);
extern U0 MemberAdd(CCmpCtrl *cc,CMemberLst *tmpm,CHashClass *tmpc,I64 mode);
extern Bool MemberLstCmp(CMemberLst *tmpm1,CMemberLst *tmpm2,I64 cnt=I64_MAX);
extern I64 MemberLstSize(CHashClass *tmpc);
#endif

U0 MemberListProbe()
{
  CHashFun owner,*fun;
  CHashClass types[5];
  CMemberLst *a,*b,*c,*d,*copy;
  CMemberLstMeta *meta;
  CCmpCtrl *cc=CmpCtrlNew;
  I64 used=Fs->data_heap->used_u8s,size,i,res=0;
  MemSet(&owner,0,sizeof(CHashFun));
  MemSet(types,0,5*sizeof(CHashClass));
  owner.type=HTT_FUN;
  owner.last_in_member_lst=&owner.member_lst_and_root;
  types[4].ptr_stars_cnt=3;
  a=MemberLstNew(REG_UNDEF);
  b=MemberLstNew(5);
  c=MemberLstNew(6);
  d=MemberLstNew(7);
  if (a->reg==REG_UNDEF && b->reg==5 && !a->next && !a->flags &&
      !a->dim.cnt && !a->member_class_base && !a->meta)
    res|=1;
  a->str=StrNew("middle");
  b->str=StrNew("alpha");
  c->str=StrNew("zulu");
  d->str=StrNew("extra");
  a->member_class=&types[4];
  b->member_class=&types[0];
  c->member_class=&types[2];
  d->member_class=&types[1];
  MemberAdd(cc,a,&owner,PRS1B_LOCAL_VAR);
  MemberAdd(cc,b,&owner,PRS1B_LOCAL_VAR);
  MemberAdd(cc,c,&owner,PRS1B_LOCAL_VAR);
  MemberAdd(cc,d,&owner,PRS1B_LOCAL_VAR);
  if (owner.member_lst_and_root==a && owner.last_in_member_lst==d &&
      a->next==b && b->next==c && c->next==d && !d->next && !owner.member_cnt)
    res|=2;
  if (a->left==c && a->right==b && b->left==d &&
      MemberFind("extra",&owner)==d && d->use_cnt==1)
    res|=4;
  if (owner.member_class_base_root==a && a->member_class_base==&types[1] &&
      a->left_class_base==b && a->right_class_base==c)
    res|=8;
  if (MemberClassBaseFind(&types[0],&owner)==b &&
      MemberClassBaseFind(&types[2],&owner)==c &&
      !MemberClassBaseFind(&types[3],&owner))
    res|=16;
  if (MemberClassBaseFind(&types[1],&owner)==a && !a->use_cnt &&
      d->member_class_base==&types[1] && !cc->warning_cnt)
    res|=32;
  copy=MemberLstNew(1);
  copy->str=StrNew("middle");
  copy->member_class=a->member_class;
  copy->member_class_base=a->member_class_base;
  // When one list ends at the limit, the other must also have ended.
  if (!MemberLstCmp(a,copy,1) && !MemberLstCmp(a,copy))
    res|=64;
  copy->next=MemberLstNew(2);
  copy->next->str=StrNew("other");
  copy->member_class_base=NULL;
  if (!MemberLstCmp(a,copy,1) && MemberLstCmp(a,copy,0))
    res|=128;
  copy->member_class_base=a->member_class_base;
  if (!MemberLstCmp(a,copy,1) || MemberLstCmp(a,copy,2))
    res&=~64;
  copy->flags=MLF_STR_DFT_AVAILABLE;
  copy->dft_val=StrNew("hello");
  if (MemberLstCmp(a,copy,1))
    res|=256;
  copy->flags|=MLF_DFT_AVAILABLE;
  a->flags=MLF_DFT_AVAILABLE;
  a->dft_val=42;
  if (!MemberLstCmp(a,copy,1))
    res|=512;
  a->flags=copy->flags;
  a->dft_val=StrNew("hello");
  if (MemberLstCmp(a,copy,1))
    res|=1024;
  a->dft_val(U8 *)[1]='a';
  if (!MemberLstCmp(a,copy,1))
    res|=2048;
  MemberLstDel(copy);
  meta=c->meta=CAlloc(sizeof(CMemberLstMeta));
  meta->flags=MLMF_IS_STR;
  meta->str=StrNew("format");
  meta->user_data=StrNew("%s");
  d->dim.next=CAlloc(sizeof(CArrayDim));
  size=Fs->data_heap->used_u8s-used;
  if (MemberLstSize(&owner)==size)
    res|=4096;
  owner.member_cnt=4;
  owner.arg_cnt=1;
  owner.size=32;
  ClassMemberLstDel(&owner);
  if (!owner.size && !owner.member_cnt && !owner.arg_cnt &&
      !owner.member_lst_and_root && !owner.member_class_base_root &&
      owner.last_in_member_lst==&owner.member_lst_and_root)
    res|=8192;
  if (Fs->data_heap->used_u8s==used)
    res|=16384;
  for (i=0;i<2;i++) {
    a=MemberLstNew(REG_UNDEF);
    a->str=StrNew("pad");
    a->member_class=&types[2];
    MemberAdd(cc,a,&owner,PRS1B_FUN_ARG);
  }
  if (!owner.member_class_base_root && !a->member_class_base &&
      owner.member_lst_and_root->left==a && owner.member_lst_and_root->use_cnt==1)
    res|=32768;
  ClassMemberLstDel(&owner);
  CmpCtrlDel(cc);
  ExePutS("I64 MemberListLocals(I64 arg){U8 *first,**second;U8 *again;"
          "first=again=NULL;second=&first;return arg+*second-again;}");
  fun=HashFind("MemberListLocals",Fs->hash_table,HTT_FUN);
  if (fun) {
    a=MemberFind("first",fun);
    b=MemberFind("second",fun);
    c=MemberFind("again",fun);
    if (a && b && c && !fun->member_lst_and_root->member_class_base &&
        !b->member_class_base && a->member_class_base==c->member_class_base &&
        MemberClassBaseFind(a->member_class-1,fun)==a &&
        !MemberClassBaseFind(a->member_class,fun))
      res|=65536;
    Free(fun->exe_addr);
    HashRemDel(fun,Fs->hash_table);
  }
  "Member list %X DONE\n",res;
}
MemberListProbe;
