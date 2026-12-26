// Check PrsGlblVarLst flags and the data portion of HashEntrySize2.
Bool GlblStorage(I64 flags,...)
{
  I64 i,size;
  CHashGlblVar *g;
  U8 *data;
  for (i=0;i<argc;i++) {
    g=HashFind(argv[i],Fs->hash_table,HTT_GLBL_VAR);
    if (!g || !g->data_addr || g->flags!=flags || g->import_name ||
        g->data_addr_rip || HashEntrySize(g)!=g->size) return FALSE;
    size=MSize2(g)+MSize2(g->str)+MSize2(g->src_link)+MSize2(g->idx)+
      LinkedLstSize(g->ie_lst)+LinkedLstSize(g->dim.next);
    if (g->fun_ptr)
      size+=HashEntrySize2(g->fun_ptr-g->fun_ptr->ptr_stars_cnt);
    if (!(flags&GVF_ALIAS)) {
      data=MAlloc(g->size);
      size+=MSize2(data);
      Free(data);
    }
    if (HashEntrySize2(g)!=size) return FALSE;
  }
  return TRUE;
}

Bool GlblDelete(I64 flags)
{
  I64 used=Fs->data_heap->used_u8s;
  CHashGlblVar *g=CAlloc(sizeof(CHashGlblVar));
  U8 *p=MAlloc(61);
  g->type=HTT_GLBL_VAR;
  g->flags=flags;
  g->size=61;
  g->data_addr=p;
  HashDel(g);
  if (flags&GVF_ALIAS) Free(p);
  return used==Fs->data_heap->used_u8s;
}

Bool GlblDefault(I64 value,I64 index,...)
{
  I64 i,j;
  CHashFun *f;
  CMemberLst *m;
  for (i=0;i<argc;i++) {
    f=HashFind(argv[i],Fs->hash_table,HTT_FUN);
    if (!f || f->arg_cnt<=index) return FALSE;
    m=f->member_lst_and_root;
    for (j=0;j<index;j++) m=m->next;
    if (!m || !(m->flags&MLF_DFT_AVAILABLE) || m->dft_val!=value)
      return FALSE;
  }
  return TRUE;
}

U0 GlobalStorage()
{
  I64 mask=0;
  if (GlblStorage(GVF_ALIAS,"ac","acd","blkdev","cmp","cnts","dbg","dev"))
    mask|=1;
  if (GlblStorage(GVF_ALIAS,"local_time_offset","rev_bits_table",
      "scrncast","set_bits_table","text","uasm"))
    mask|=2;
  if (GlblStorage(GVF_ALIAS,"sys_clip_doc","sys_macro_head","sys_macro_task",
      "sys_os_version","sys_task_being_scrn_updated","sys_winmgr_task"))
    mask|=4;
  if (GlblStorage(GVF_ALIAS|GVF_FUN,"fp_doc_put","fp_getstr2",
      "fp_set_std_palette","fp_update_ctrls"))
    mask|=8;
  if (GlblStorage(GVF_ARRAY|GVF_ALIAS,"mon_start_days1","mon_start_days2"))
    mask|=16;
  if (GlblStorage(0,"in_plot_l","in_plot_r","wall","winmgr","old_ms"))
    mask|=32;
  if (GlblStorage(0,"ctrl_L_footer","doldoc","ext_ASCII_task","fm_ms_str"))
    mask|=64;
  if (GlblStorage(0,"gr","music","god"))
    mask|=128;
  if (GlblStorage(0,"ins_reg","registry_version","sys_cur_submenu_entry",
      "sys_macro_repeat_n","sys_registry_doc"))
    mask|=256;
  if (GlblStorage(0,"pf_array","pf_buf_in_ptr","pf_cpu","pf_depth",
      "pf_jiffy_end","pf_jiffy_start","pf_prof_active"))
    mask|=512;
  if (GlblStorage(GVF_FUN,"fp_old_final_scrn_update"))
    mask|=1024;
  if (GlblStorage(GVF_ARRAY,"god_complex_songs","god_normal_songs",
      "god_simple_songs"))
    mask|=2048;
  if (GlblStorage(GVF_ARRAY,"captured_macro_name","highlight_hash_type_colors",
      "sys_msg_flags"))
    mask|=4096;
  if (GlblDelete(0)) mask|=8192;
  if (GlblDelete(GVF_ALIAS)) mask|=16384;
  if (GlblDefault(gr.dc,0,"DCClipLine","DCExt","DCSymmetry3Set",
      "DCSymmetrySet","DCThickScale","Gr2BSpline","Gr2BSpline3","Gr2Bezier",
      "Gr2Bezier3","Gr3BSpline","Gr3BSpline3","Gr3Bezier","Gr3Bezier3",
      "Gr3Mesh","GrArrow3","GrBlot","GrBlot3","GrBorder","GrCircle",
      "GrCircle3","GrClamp","GrEllipse","GrEllipse3","GrFillCircle",
      "GrFillPoly3","GrFillSemiCircle","GrFillTri0","GrFloodFill",
      "GrFloodFill3","GrHLine","GrLine","GrLine3","GrLineFat3","GrPeek",
      "GrPeek0","GrPlot","GrPlot0","GrPlot1","GrPlot3","GrPlot3B","GrPrint",
      "GrPrint3","GrPutChar","GrPutChar3","GrPutS","GrRect","GrRect3",
      "GrRectB","GrRegPoly","GrRegPoly3","GrTextBox3","GrTextDiamond3",
      "GrVLine","GrVPrint","GrVPrint3","GrVPutS","Sprite3","Sprite3B",
      "Sprite3Mat4x4B","Sprite3XB","Sprite3YB","Sprite3ZB") &&
      GlblDefault(gr.dc,1,"GRScrnCaptureRead") &&
      GlblDefault(char_bmp_alpha,1,"Words")) mask|=32768;
  "Global storage %X DONE\n",mask;
}

GlobalStorage;
