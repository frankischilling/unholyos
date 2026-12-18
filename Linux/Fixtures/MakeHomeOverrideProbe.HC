U0 MakeHomeOverrideProbe(U8 *directory)
{
  Bool was_raw=Raw(ON);
  "\nMakeHome override %s %s %d\n",directory,Fs->cur_dir,
      HashFind("hs_boot_order",Fs->hash_table,HTT_GLBL_VAR)!=NULL;
  "Home native fallbacks %d %d\n",HashFind("F",Fs->hash_table,HTT_FUN)!=NULL,
      keydev.put_key_head.next->priority==0x20000000;
  Raw(was_raw);
}

MakeHomeOverrideProbe(__DIR__);
Cd(__DIR__);;
Cd("..");;
