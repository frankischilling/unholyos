// DefineLstLoad copies the list but keeps each index in the original literal.
I64 RecheckSpriteMenu(U8 *initializer,U8 *name,I64 count,U8 *first,U8 *last)
{
  CHashDefineStr *old=HashFind(name,Fs->hash_table,HTT_DEFINE_STR),*list;
  CHashFun *fun=HashFind(initializer,Fs->hash_table,HTT_FUN);
  U0 (*init)();
  U8 *p,*data,save;
  I64 i,flags=0;
  if (!fun || !old || old->cnt!=count)
    return 0;
  init=fun->exe_addr;
  (*init)();
  list=HashFind(name,Fs->hash_table,HTT_DEFINE_STR);
  if (!list || list==old)
    return 0;
  if (list->cnt==count && list->data!=old->data && list->sub_idx!=old->sub_idx) {
    flags|=1;
    if (!StrCmp(list->src_link,old->src_link) && StrMatch("AD:0x",list->src_link))
      flags|=2;
    if (!StrCmp(list->sub_idx[0],first) && !StrCmp(list->sub_idx[count-1],last))
      flags|=4;
    p=list->sub_idx[0];
    data=list->data;
    for (i=0;i<count;i++) {
      if (list->sub_idx[i]!=p || old->sub_idx[i]!=p || StrCmp(p,data))
        break;
      data+=StrLen(p)+1;
      p+=StrLen(p)+1;
    }
    if (i==count && !*p && !*data)
      flags|=8;
    p=list->sub_idx[0];
    save=*p;
    *p='!';
    if (*old->sub_idx[0]=='!' && *list->data==save && *old->data==save)
      flags|=16;
    *p=save;
    if (Define(name)==list->data && DefineSub(0,name)==p)
      flags|=32;
    if (DefineSub(count-1,name)==list->sub_idx[count-1])
      flags|=64;
  }
  Free(list->sub_idx);
  HashRemDel(list,Fs->hash_table);
  if (HashFind(name,Fs->hash_table,HTT_DEFINE_STR)==old)
    flags|=128;
  return flags;
}

U0 GrInitMenus()
{
  I64 editor,paint,rainbow=0;
  CHashDefineStr *colors=HashFind("ST_RAINBOW_10",Fs->hash_table,HTT_DEFINE_STR);
  editor=RecheckSpriteMenu("GrInit3","ST_SPRITE_ED_MENU",15,"Select/Unselect All","Main Menu");
  paint=RecheckSpriteMenu("GrInit4","ST_SPRITE_BITMAP_MENU",27,"Exit","Save GR");
  if (colors && colors->cnt==10 && StrMatch("AD:0x",colors->src_link))
    rainbow|=1;
  if (!StrCmp(DefineSub(0,"ST_RAINBOW_10"),"BLACK") &&
      !StrCmp(DefineSub(9,"ST_RAINBOW_10"),"WHITE") &&
      gr_rainbow_10[2]==RED && gr_rainbow_10[7]==PURPLE)
    rainbow|=2;
  "Sprite menus %X %X %X DONE\n",editor,paint,rainbow;
}
GrInitMenus;
