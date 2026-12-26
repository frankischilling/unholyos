// Reenter the graphics initializers with scratch data, then restore Adam.
Bool RecheckSpriteLists()
{
  CHashDefineStr *types=HashFind("ST_SPRITE_ELEM_TYPES",Fs->hash_table,HTT_DEFINE_STR),
    *codes=HashFind("ST_SPRITE_ELEM_CODES",Fs->hash_table,HTT_DEFINE_STR),*t,*c;
  I64 i;
  Bool ok=TRUE;
  GrInit1;
  t=HashFind("ST_SPRITE_ELEM_TYPES",Fs->hash_table,HTT_DEFINE_STR);
  c=HashFind("ST_SPRITE_ELEM_CODES",Fs->hash_table,HTT_DEFINE_STR);
  if (t==types || c==codes || t->cnt!=SPT_TYPES_NUM || c->cnt!=SPT_TYPES_NUM)
    return FALSE;
  if (t->data==types->data || c->data==codes->data ||
      StrCmp(t->src_link,types->src_link) || StrCmp(c->src_link,codes->src_link) ||
      !StrCmp(t->src_link,c->src_link))
    ok=FALSE;
  for (i=0;i<SPT_TYPES_NUM;i++)
    if (t->sub_idx[i]!=types->sub_idx[i] || c->sub_idx[i]!=codes->sub_idx[i])
      ok=FALSE;
  Free(t->sub_idx);
  Free(c->sub_idx);
  HashRemDel(t,Fs->hash_table);
  HashRemDel(c,Fs->hash_table);
  return ok;
}

U0 GrInitReentry()
{
  I64 i,flags,mask=0;
  CGrGlbls *old=MAlloc(sizeof(CGrGlbls));
  CTask *task=CAlloc(sizeof(CTask)),*manager;
  CHashDefineStr *codes;
  CHashGeneric *code;
  CHash *entry;
  Bool pending;
  flags=GetRFlags;
  CLI
  MemCpy(old,&gr,sizeof(CGrGlbls));
  manager=sys_winmgr_task;
  pending=Bt(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0);
  try {
    if (RecheckSpriteLists) mask|=1;
    // GrInit2 uses the current task's list, including aliases.
    codes=DefineLstLoad("ST_SPRITE_ELEM_CODES","Point\0@Pt\0Line\0");
    GrInit2;
    Free(codes->sub_idx);
    HashRemDel(codes,Fs->hash_table);
    code=HashFind("Pt",gr.sprite_hash,SPHT_ELEM_CODE);
    if (code && !code->user_data0 && !HashFind("Mesh",gr.sprite_hash,SPHT_ELEM_CODE))
      mask|=2;
    code=HashFind("Line",gr.sprite_hash,SPHT_ELEM_CODE);
    if (code && code->user_data0==1 && gr.sprite_hash->mask==511 &&
        gr.scrn_zoom==1 && fp_set_std_palette==&PaletteSetStd)
      mask|=4;
    if (gr.dc->mem_task==Fs && gr.dc->body[0]==TRANSPARENT &&
        gr.dc->body[GR_WIDTH*GR_HEIGHT-1]==TRANSPARENT &&
        gr.dc1!=old->dc1 && gr.dc2!=old->dc2 && gr.dc_cache!=old->dc_cache &&
        gr.scrn_image!=old->scrn_image && gr.zoomed_dc!=old->zoomed_dc)
      mask|=8;

    MemSetU16(gr.win_z_buf,7,TEXT_ROWS*TEXT_COLS);
    task->win_z_num=9;
    task->win_left=-3;
    task->win_right=4;
    task->win_top=2;
    task->win_bottom=3;
    WinZBufFill(task);
    if (gr.win_z_buf[TEXT_COLS]==9 && gr.win_z_buf[4*TEXT_COLS+5]==9 &&
        gr.win_z_buf[4*TEXT_COLS+6]==7 && gr.win_z_buf[5*TEXT_COLS]==7)
      mask|=16;
    task->win_z_num=11;
    Bts(&task->display_flags,DISPLAYf_NO_BORDER);
    task->win_left=TEXT_COLS+8;
    task->win_top=TEXT_ROWS+1;
    WinZBufFill(task);
    if (gr.win_z_buf[TEXT_COLS*TEXT_ROWS-1]==11 && gr.win_z_buf[TEXT_COLS*TEXT_ROWS-2]==7)
      mask|=32;
    Bts(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0);
    gr.highest_uncovered=16;
    MemSet(gr.win_uncovered_bitmap,0xFF,8192);
    sys_winmgr_task=NULL;
    WinZBufUpdate;
    sys_winmgr_task=manager;
    if (!gr.highest_uncovered && !Bt(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0) &&
        gr.win_uncovered_bitmap[0]==0xA80 && gr.win_uncovered_bitmap[1]==0xFF00)
      mask|=64;

    DCDel(gr.zoomed_dc);
    DCDel(gr.scrn_image);
    DCDel(gr.dc1);
    DCDel(gr.dc);
    DCDel(gr.dc_cache);
    DCDel(gr.dc2);
    Free(gr.win_z_buf);
    Free(gr.win_uncovered_bitmap);
    Free(gr.vga_text_cache);
    Free(gr.text_base);
    Free(gr.to_8_colors);
    Free(gr.to_8_bits);
    for (i=0;i<=gr.sprite_hash->mask;i++)
      for (entry=gr.sprite_hash->body[i];entry;entry=entry->next)
        entry->type=0;
    HashTableDel(gr.sprite_hash);
  } catch {
    Fs->catch_except=TRUE;
    mask=0;
  }
  sys_winmgr_task=manager;
  if (pending) Bts(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0);
  else Btr(&sys_semas[SEMA_UPDATE_WIN_Z_BUF],0);
  MemCpy(&gr,old,sizeof(CGrGlbls));
  SetRFlags(flags);
  Free(task);
  Free(old);
  "Graphics reentry %X DONE\n",mask;
}

GrInitReentry;
