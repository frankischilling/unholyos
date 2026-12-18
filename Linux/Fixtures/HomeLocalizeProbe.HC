U8 *hs_boot_directory;
U8 *hs_localize_cwd=StrNew(Fs->cur_dir);
I64 hs_boot_order=1;

U0 HomeLocalizeProbe(U8 *directory="T:/")
{
  hs_boot_directory=StrNew(directory);
}

HomeLocalizeProbe(__DIR__);
