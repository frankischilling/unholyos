// Inspect the live declarations from KernelA.HH, KernelB.HH and Adam.
CHashClass *HdrClass(U8 *name)
{
  return HashFind(name,Fs->hash_table,HTT_CLASS|HTT_INTERNAL_TYPE);
}

CMemberLst *HdrField(CHashClass *c,I64 index)
{
  CMemberLst *m;
  if (!c || index>=c->member_cnt) return NULL;
  m=c->member_lst_and_root;
  while (m && index-->0) m=m->next;
  return m;
}

Bool HdrSlot(CHashClass *c,I64 i,U8 *name,I64 offset,I64 size,U8 *type=NULL)
{
  CMemberLst *m=HdrField(c,i);
  return m && !StrCmp(m->str,name) && m->offset==offset && m->size==size &&
    !m->dim.cnt && (!type || m->member_class==HdrClass(type));
}

Bool HdrCallback(U8 *name,Bool dft)
{
  CHashGlblVar *g=HashFind(name,Fs->hash_table,HTT_GLBL_VAR);
  CHashFun *f;
  CMemberLst *m;
  if (!g || !g->fun_ptr || g->var_class!=HdrClass("I64i")+1 ||
      g->dim.cnt || g->dim.total_cnt!=1) return FALSE;
  f=g->fun_ptr-g->fun_ptr->ptr_stars_cnt;
  m=HdrField(f,0);
  return m && f->arg_cnt==1 && m->size==8 && m->offset==16 &&
    m->flags==dft && (!dft || !m->dft_val);
}

U0 HeaderLayout()
{
  I64 mask=0;
  CHashClass *c=HdrClass("CArcEntry"),*base;
  CMemberLst *m;
  CHashFun *f;
  if (c && c->member_cnt==5 && HdrSlot(c,3,"pad",11,1,"U8") &&
      HdrSlot(c,4,"pad",12,4,"U32") && MemberFind("pad",c)==HdrField(c,3))
    mask|=1;
  if (HdrSlot(HdrClass("CBpt"),3,"pad",17,7,"U8") &&
      HdrSlot(HdrClass("CAsmArg"),11,"pad",99,5,"Bool") &&
      HdrSlot(HdrClass("CAsmIns"),14,"pad",168,2,"Bool") &&
      HdrSlot(HdrClass("CCmpCtrl"),44,"pad",388,4,"Bool"))
    mask|=2;
  c=HdrClass("CTask");
  m=HdrField(c,77);
  if (c && c->member_cnt==105 && HdrSlot(c,77,"pad",891,5,"U8") &&
      m->dim.total_cnt==5 && m->dim.next && m->dim.next->cnt==5 &&
      HdrSlot(c,90,"next_cc",1024,8) && HdrSlot(c,91,"last_cc",1032,8) &&
      HdrSlot(c,93,"task_end_cb",1048,8) && c->last_in_member_lst==HdrField(c,104))
    mask|=4;
  c=HdrClass("CICType");
  if (c && c->fwd_class==HdrClass("U16") && c->size==2 &&
      !c->flags && c->raw_type==RT_I64 && HdrClass("CDate")->fwd_class==HdrClass("I64") &&
      HdrClass("CBGR24")->fwd_class==HdrClass("U32") &&
      HdrClass("CAbsCntsI64")->fwd_class==HdrClass("I64"))
    mask|=8;
  c=HdrClass("CDocEntry");
  base=HdrClass("CDocEntryBase");
  if (c && base && c->base_class==base && c->member_cnt==23 &&
      HdrSlot(c,0,"attr",88,8) && HdrSlot(c,2,"left_cb",88,8) &&
      HdrSlot(c,6,"right_cb",104,8) && HdrSlot(c,9,"tag_cb",120,8) &&
      MemberFind("tag",c)==MemberFind("tag",base))
    mask|=16;
  c=HdrClass("CDoc");
  if (HdrSlot(c,1,"flags",88,8,"I64") && HdrSlot(c,2,"locked_flags",96,8,"I64") &&
      HdrSlot(c,15,"page_line_num",176,4) && HdrSlot(c,31,"doc_signature",272,4) &&
      HdrSlot(c,38,"left_click_link",576,8) && HdrSlot(c,42,"user_put_s",608,8) &&
      HdrSlot(c,46,"settings_head",688,24) && HdrSlot(c,47,"undo_head",712,48))
    mask|=32;
  c=HdrClass("CDC");
  if (c && c->member_cnt==43 && HdrSlot(c,1,"cdt",0,8,"CDate") &&
      HdrSlot(c,22,"transform",232,8) && HdrSlot(c,23,"lighting",240,8) &&
      HdrSlot(c,28,"pad",300,4,"I32") && HdrSlot(c,36,"pad",356,4,"U32"))
    mask|=64;
  m=HdrField(c,22);
  if (m && m->fun_ptr) {
    f=m->fun_ptr-m->fun_ptr->ptr_stars_cnt;
    if (HdrSlot(f,1,"x",24,8) && HdrSlot(f,2,"y",32,8) && HdrSlot(f,3,"z",40,8))
      mask|=128;
  }
  c=HdrClass("CMathODE");
  if (HdrSlot(c,38,"derive",304,8) && HdrSlot(c,39,"mp_derive",312,8) &&
      HdrSlot(HdrClass("CTaskSettings"),6,"draw_it",48,8) &&
      HdrSlot(HdrClass("CTaskSettings"),7,"task_end_cb",56,8))
    mask|=256;
  f=HashFind("MacroTask",Fs->hash_table,HTT_FUN);
  if (HdrSlot(f,0,"_anon_",16,8,"I64") &&
      f->member_lst_and_root->flags==MLF_NO_UNUSED_WARN)
    mask|=512;
  f=HashFind("ACPutChoices",Fs->hash_table,HTT_FUN);
  if (HdrSlot(f,3,"force_refresh",40,8,"Bool") &&
      HdrSlot(HashFind("AutoComplete",Fs->hash_table,HTT_FUN),0,"val",16,8,"Bool"))
    mask|=1024;
  if (HdrCallback("fp_getstr2",TRUE) && HdrCallback("fp_doc_put",TRUE) &&
      HdrCallback("fp_update_ctrls",FALSE) && HdrCallback("fp_old_final_scrn_update",FALSE))
    mask|=2048;
  "Header layout %X DONE\n",mask;
}

HeaderLayout;
