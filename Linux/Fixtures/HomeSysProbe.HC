// Exercises the replaceable startup hooks in Terry A. Davis's HomeSys.HC.
I64 hs_user_count=0,hs_srv_count=0;
Bool hs_inherited;
hs_inherited=HashFind("UserStartUp",Fs->hash_table,HTT_FUN|HTT_EXPORT_SYS_SYM) ||
    HashFind("SrvStartUp",Fs->hash_table,HTT_FUN|HTT_EXPORT_SYS_SYM);

U0 UserStartUp()
{
  DocTermNew;
  LBts(&Fs->display_flags,DISPLAYf_SHOW);
  WinToTop;
  WinZBufUpdate;
  hs_user_count++;
}

U0 SrvStartUp()
{
  DocTermNew;
  LBts(&Fs->display_flags,DISPLAYf_SHOW);
  WinToTop;
  WinZBufUpdate;
  hs_srv_count++;
}

U0 HomeSysProbe(U8 *directory="T:/")
{
  CTask *task=User;
  I64 result=PopUpPrint("6*7;");
  Bool was_raw=Raw(ON);
  "\nHomeSys %s %d %d %d %d %d\n",directory,hs_user_count,hs_srv_count,
        result,task && DocPut(task),hs_inherited;
  "Home hooks %s %d %d %s %s\n",hs_boot_directory,hs_boot_order,HSWrapper(40),
        hs_localize_cwd,hs_wrapper_cwd;
  "Home native fallbacks %d %d\n",HashFind("F",Fs->hash_table,HTT_FUN)!=NULL,
      keydev.put_key_head.next->priority==0x20000000;
  Raw(was_raw);
}

HomeSysProbe(__DIR__);
Cd(__DIR__);;
