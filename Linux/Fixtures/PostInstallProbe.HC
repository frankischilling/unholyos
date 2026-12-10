Bool PostInstallAccountFile(U8 *name)
{
  U8 *src=MStrPrint("T:/Demo/AcctExample/%s",name),
     *dst=MStrPrint("B:/PostHome/%s",name),*a,*b;
  I64 a_size,b_size;
  Bool res;
  a=FileRead(src,&a_size);
  b=FileRead(dst,&b_size);
  res=a && b && a_size==b_size && !MemCmp(a,b,a_size);
  Free(a);
  Free(b);
  Free(src);
  Free(dst);
  return res;
}

U0 PostInstallProbe(Bool staff,Bool bundled=FALSE)
{
  CBlkDev *bd;
  CHashSrcSym *staff_fun,*std_fun;
  CDoc *old_registry=sys_registry_doc,*registry;
  U8 *old_home=blkdev.home_dir,*data;
  CTaskSettings *settings=Fs->next_settings;
  I64 left=Fs->win_left,right=Fs->win_right,top=Fs->win_top,bottom=Fs->win_bottom,
      host_vm=ins_reg.host_vm,flags=Fs->display_flags,res=0,size;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=32767;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  DirMk("B:/PostHome");
  registry=DocNew("B:/PostInstall.HC.Z");
  sys_registry_doc=registry;
  if (bundled)
    blkdev.home_dir="T:/Home";
  else
    blkdev.home_dir="B:/PostHome";
  ins_reg.host_vm=VM_QEMU;
  if (staff)
    TOSStaffIns;
  else
    TOSStdIns;
  if (Fs->next_settings==settings && Fs->win_left==left && Fs->win_right==right &&
      Fs->win_top==top && Fs->win_bottom==bottom && Fs->display_flags==flags)
    res|=1;
  data=DocSave(registry,&size);
  if (data && StrFind("TOSBootHDIns;",data)) res|=2;
  if (data && StrFind("TOSRegen;",data)) res|=4;
  if (PostInstallAccountFile("PersonalNotes.DD") &&
      PostInstallAccountFile("MakeHome.HC") &&
      PostInstallAccountFile("TOS/TOSDistro.HC")) res|=8;
  if (!IsDir("B:/PostHome/Sup1") && !IsDir("B:/PostHome/Sup2") &&
      !IsDir("B:/PostHome/Sup3")) res|=16;
  staff_fun=HashFind("TOSStaffIns",Fs->hash_table,HTT_FUN);
  std_fun=HashFind("TOSStdIns",Fs->hash_table,HTT_FUN);
  if (staff_fun && !(staff_fun->type&HTF_PUBLIC) && staff_fun->idx &&
      !StrCmp(staff_fun->idx,"Misc/TOS") && std_fun && std_fun->type&HTF_PUBLIC &&
      std_fun->idx && !StrCmp(std_fun->idx,"Misc/TOS")) res|=32;
  Free(data);
  sys_registry_doc=old_registry;
  blkdev.home_dir=old_home;
  ins_reg.host_vm=host_vm;
  DocDel(registry);
  "Post install %X DONE\n",res;
}
