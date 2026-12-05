U8 *hs_boot_directory;
I64 hs_boot_order=1;

U0 HomeLocalizeProbe(U8 *directory="T:/")
{
  hs_boot_directory=StrNew(directory);
}

HomeLocalizeProbe(__DIR__);
