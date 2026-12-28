// This disc runs before HomeSys.HC. Terry A. Davis's Who creates a user
// terminal for help comments, including from DocLinkChk with EDF_BAIL.
I64 link_user_count=0;

U0 UserStartUp()
{
  DocTermNew;
  LBts(&Fs->display_flags,DISPLAYf_SHOW);
  WinToTop;
  WinZBufUpdate;
  link_user_count++;
}

Ed("HI:LinkUserTest",EDF_BAIL);;
"Link user %d DONE\n",link_user_count;
