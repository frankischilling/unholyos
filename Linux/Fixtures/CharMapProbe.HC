// Kernel/KernelC.HH declares Terry A. Davis's Kernel/StrA.HC bitmaps.
Bool CharMapDecl(U8 *name,U32 *data)
{
  CHashGlblVar *v=HashFind(name,Fs->hash_table,HTT_GLBL_VAR);

  return v && v->type&HTF_PUBLIC && v->size==64 && v->data_addr==data &&
         v->flags==(GVF_ALIAS|GVF_ARRAY) && !v->import_name &&
         v->var_class && !StrCmp(v->var_class->str,"U32") &&
         v->dim.total_cnt==16 && v->dim.next && v->dim.next->cnt==16 &&
         v->idx && !StrCmp(v->idx,"Char/BitMaps") &&
         v->src_link && StrMatch("/Kernel/StrA.HC",v->src_link);
}

U0 CharMapProbe()
{
  I64 count=0,checks=0;
  CCmpCtrl *cc;
  if (CharMapDecl("char_bmp_alpha",char_bmp_alpha)) count++;
  if (CharMapDecl("char_bmp_alpha_numeric",char_bmp_alpha_numeric)) count++;
  if (CharMapDecl("char_bmp_alpha_numeric_no_at",char_bmp_alpha_numeric_no_at)) count++;
  if (CharMapDecl("char_bmp_word",char_bmp_word)) count++;
  if (CharMapDecl("char_bmp_filename",char_bmp_filename)) count++;
  if (CharMapDecl("char_bmp_dec_numeric",char_bmp_dec_numeric)) count++;
  if (CharMapDecl("char_bmp_hex_numeric",char_bmp_hex_numeric)) count++;
  if (CharMapDecl("char_bmp_white_space",char_bmp_white_space)) count++;
  if (CharMapDecl("char_bmp_non_eol_white_space",char_bmp_non_eol_white_space)) count++;
  if (CharMapDecl("char_bmp_zero_cr_nl_cursor",char_bmp_zero_cr_nl_cursor)) count++;
  if (CharMapDecl("char_bmp_zero_tab_cr_nl_cursor",char_bmp_zero_tab_cr_nl_cursor)) count++;
  if (CharMapDecl("char_bmp_zero_tab_cr_nl_cursor_dollar",char_bmp_zero_tab_cr_nl_cursor_dollar)) count++;
  if (CharMapDecl("char_bmp_macro",char_bmp_macro)) count++;
  if (CharMapDecl("char_bmp_printable",char_bmp_printable)) count++;
  if (CharMapDecl("char_bmp_displayable",char_bmp_displayable)) count++;
  if (CharMapDecl("char_bmp_safe_dollar",char_bmp_safe_dollar)) count++;
  if (CharMapDecl("char_bmp_non_eol",char_bmp_non_eol)) count++;

  if (sizeof(char_bmp_alpha)==64 && sizeof(char_bmp_non_eol)==64 &&
      sizeof(char_bmp_macro)==64 && char_bmp_macro[3]==0x7FFFFFFF)
    checks|=1;
  if (char_bmp_alpha_numeric[2]==0x87FFFFFF &&
      char_bmp_alpha_numeric_no_at[2]==0x87FFFFFE &&
      char_bmp_word[1]==0x03FF0080 && char_bmp_non_eol[15]==0xFFFFFFFF)
    checks|=2;
  cc=CmpCtrlNew("abc;",CCF_DONT_FREE_BUF);
  if (cc->char_bmp_alpha_numeric==char_bmp_alpha_numeric)
    checks|=4;
  CmpCtrlDel(cc);
  cc=CmpCtrlNew("abc;",CCF_DONT_FREE_BUF|CCF_KEEP_AT_SIGN);
  if (cc->char_bmp_alpha_numeric==char_bmp_alpha_numeric_no_at)
    checks|=8;
  CmpCtrlDel(cc);
  "Character bitmaps %d %X DONE\n",count,checks;
}
CharMapProbe;
