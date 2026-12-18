Bool AdamPaletteAOT()
{
  CHash *entry;
  Bool (*imports)(CBGR48 *standard,CBGR48 *gray,U8 *rainbow);
  if (BootProbeProject("::/AdamPaletteProbe.HC",,"B:/AdamPaletteProbe.BIN.Z") ||
      !Load("B:/AdamPaletteProbe.BIN.Z",LDF_SILENT) ||
      !(entry=HashFind("AdamPaletteImports",Fs->hash_table,HTT_EXPORT_SYS_SYM)))
    return FALSE;
  imports=HashVal(entry);
  return imports(gr_palette_std,gr_palette_gray,gr_rainbow_10);
}

"Adam palette module %d DONE\n",AdamPaletteAOT;
