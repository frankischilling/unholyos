U0 MakeHomeOverrideProbe(U8 *directory)
{
  Bool was_raw=Raw(ON);
  "\nMakeHome override %s %d\n",directory,
      HashFind("hs_boot_order",Fs->hash_table,HTT_GLBL_VAR)!=NULL;
  Raw(was_raw);
}

MakeHomeOverrideProbe(__DIR__);
Cd(__DIR__);;
Cd("..");;
