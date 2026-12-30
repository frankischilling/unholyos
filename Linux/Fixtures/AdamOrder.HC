// MakeAdam.HC includes Gr/MakeGr before DolDoc/MakeDoc, then sets RLf_DOC.
// Check that Adam owns one copy of each definition.
Bool AdamListOwn(U8 *name)
{
  CHashTable *table=Fs->hash_table;
  if (!HashSingleTableFind(name,table,HTT_DEFINE_STR))
    return FALSE;
  while (table=table->next)
    if (HashSingleTableFind(name,table,HTT_DEFINE_STR))
      return FALSE;
  return TRUE;
}

U0 AdamOrder()
{
  I64 bits=0;
  if (AdamListOwn("ST_RAINBOW_10")) bits|=1;
  if (AdamListOwn("ST_DOC_CMDS")) bits|=2;
  if (AdamListOwn("ST_DOC_FLAGS")) bits|=4;
  if (AdamListOwn("ST_LINK_TYPES")) bits|=8;
  if (sys_clip_doc && Bt(&sys_run_level,RLf_DOC)) bits|=16;
  if (AdamListOwn("ST_HOST_OSES")) bits|=32;
  if (AdamListOwn("ST_BIBLE_LINES")) bits|=64;
  if (AdamListOwn("DD_KERNEL")) bits|=128;
  "Adam definitions %X DONE\n",bits;
}

AdamOrder;

// Terry A. Davis's SpriteMesh.HC and DocGr.HC each define DrawIt.
Bool AdamPicker(U8 *name,U8 *addr,I64 args,Bool pub=TRUE)
{
  CHashFun *f=HashFind(name,Fs->hash_table,HTT_FUN);
  return f && f->exe_addr==addr && f->arg_cnt==args &&
         !!(f->type&HTF_PUBLIC)==pub && !(f->type&HTF_UNRESOLVED) &&
         f->flags==1<<Ff_RET1 && !f->import_name && f->dbg_info &&
         f->src_link && StrMatch("/Adam/DolDoc/DocGr.HC",f->src_link);
}

U0 AdamDocGr()
{
  I64 bits=0;
  CHashFun *mesh=HashFind("DrawIt",Fs->hash_table,HTT_FUN,2);
  CHashClass *form=HashFind("CTransformForm",Fs->hash_table,HTT_CLASS);
  if (AdamPicker("PopUpColor",&PopUpColor,3)) bits|=1;
  if (AdamPicker("PopUpColorLighting",&PopUpColorLighting,1)) bits|=2;
  if (AdamPicker("PopUpTransform",&PopUpTransform,1)) bits|=4;
  if (AdamPicker("DrawIt",&DrawIt,2,FALSE)) bits|=8;
  if (AdamPicker("DitherColor2",&DitherColor2,1,FALSE)) bits|=16;
  if (AdamPicker("PopUpColorDither",&PopUpColorDither,1)) bits|=32;
  if (mesh && mesh->exe_addr!=&DrawIt && mesh->src_link &&
      StrMatch("/Adam/Gr/SpriteMesh.HC",mesh->src_link) &&
      !HashFind("DrawIt",Fs->hash_table,HTT_FUN,3)) bits|=64;
  if (form && form->size==72 && form->member_cnt==9 && PU_SPACING==10 &&
      offset(CTransformForm.x_offset)==48 && offset(CTransformForm.z_offset)==64)
    bits|=128;
  "Adam picker %X DONE\n",bits;
}

AdamDocGr;
