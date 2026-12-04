#ifjit
Bool AdamPaletteSources()
{
  U8 *name="GrPaletteIndicesSet\0GrPaletteColorSet\0GrPaletteColorGet\0"
           "GrPaletteGet\0GrPaletteSet\0PaletteSetStd\0"
           "gr_rainbow_10\0gr_palette_std\0gr_palette_gray\0";
  CHashSrcSym *sym;
  for (;*name;name+=StrLen(name)+1) {
    sym=HashFind(name,Fs->hash_table,HTT_FUN|HTT_GLBL_VAR);
    if (!sym || !sym->src_link || !StrMatch("/Adam/Gr/GrPalette.HC",sym->src_link))
      return FALSE;
  }
  return TRUE;
}

U0 AdamPaletteProbe()
{
  CBGR48 saved=gr_palette_std[BROWN],dac[COLORS_NUM],color=0xFFFF00000000;
  CDC *dc,*loaded;
  U8 *data;
  I64 size,used,checks=0;
  if (AdamPaletteSources) checks|=1;
  if (DefineCnt("ST_RAINBOW_10")==10 &&
      !StrCmp(DefineSub(3,"ST_RAINBOW_10"),"LTRED") &&
      gr_rainbow_10[3]==LTRED && gr_palette_gray[LTGRAY]==0x777777777777)
    checks|=2;
  if (fp_set_std_palette==&PaletteSetStd) checks|=4;
  GrPaletteGet(dac);
  gr_palette_std[BROWN]=color;
  dc=DCNew(8,8);
  if (dc) {
    if (dc->palette[BROWN]==color) checks|=8;
    data=DCSave(dc,&size,0);
    if (data) {
      loaded=DCLoad(data,&used);
      if (loaded && used==size && !(loaded->flags&DCF_PALETTE) &&
          loaded->palette[BROWN]==color)
        checks|=16;
      DCDel(loaded);
      Free(data);
    }
    DCDel(dc);
  }
  PaletteSetStd;
  if (GrPaletteColorGet(BROWN)==color) checks|=32;
  gr_palette_std[BROWN]=saved;
  GrPaletteSet(dac);
  "Adam palette %X DONE\n",checks;
}

AdamPaletteProbe;
#else
public Bool AdamPaletteImports(CBGR48 *standard,CBGR48 *gray,U8 *rainbow)
{
  return gr_palette_std==standard && gr_palette_gray==gray &&
      gr_rainbow_10==rainbow && gr_rainbow_10[3]==LTRED;
}
#endif
