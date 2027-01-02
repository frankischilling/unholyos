// Terry A. Davis's two Install.HC files run in a private RAM disk home.
I64 AccountInstall(U8 *installer,U8 *dir)
{
  I64 bits=0;
  if (!FileFind(dir)) bits|=1;
  if (ExeFile(installer)==1 && IsDir(dir)) bits|=2;
  if (!ExeFile(installer) && IsDir(dir)) bits|=4;
  return bits;
}

I64 AccountDirs()
{
  I64 bits=0;
  U8 *home=blkdev.home_dir;
  if (!DirMk("B:/AccountApps")) return 0;
  blkdev.home_dir="B:/AccountApps";
  try {
    bits=AccountInstall("::/Apps/Span/Install.HC","B:/AccountApps/Span");
    bits|=AccountInstall("::/Apps/ToTheFront/Install.HC","B:/AccountApps/ToTheFront")<<3;
  } catch
    PutExcept;
  blkdev.home_dir=home;
  return bits;
}

CTaskSettings *account_settings;
I64 account_draw;

Bool AccountPixel(CDC *dc,I64 x,I64 y,I64 color)
{
  I64 i;
  for (i=0;i<500;i++) {
    if (Bt(&dc->win_task->task_flags,TASKf_IDLE) && GrPeek(dc,x,y)==color)
      return TRUE;
    Sleep(5);
  }
  return FALSE;
}

// The account's LightTable draws on an alias of gr.dc. The larger
// Demo/Graphics program with the same name has a different interface.
U0 AccountPen(CTask *p)
{
  I64 i;
  CDC *dc;
  for (i=0;i<1000;i++) {
    if (p->next_settings!=account_settings && Bt(&p->task_flags,TASKf_IDLE))
      break;
    Sleep(5);
  }
  if (i<1000) {
    dc=DCAlias(,p);
    if (GrPeek(dc,130,90)==TRANSPARENT) account_draw|=1;
    TaskMsg(p,NULL,MSG_MS_R_UP,100,90,0);
    TaskMsg(p,NULL,MSG_MS_MOVE,120,80,0);
    TaskMsg(p,NULL,MSG_MS_L_UP,160,90,0);
    if (AccountPixel(dc,130,90,LTRED) && GrPeek(dc,110,85)==TRANSPARENT)
      account_draw|=2;
    TaskMsg(p,NULL,MSG_KEY_DOWN,'\n',28,0);
    if (AccountPixel(dc,130,90,TRANSPARENT)) account_draw|=4;
    TaskMsg(p,NULL,MSG_MS_L_DOWN,100,140,0);
    for (i=100;i<=160;i+=30) {
      if (i!=100) TaskMsg(p,NULL,MSG_MS_MOVE,i,140,0);
      TaskMsg(p,NULL,MSG_MS_L_UP,i,140,0);
    }
    TaskMsg(p,NULL,MSG_MS_R_UP,160,140,0);
    if (AccountPixel(dc,160,140,WHITE) && GrPeek(dc,100,140)==WHITE &&
        GrPeek(dc,130,140)==WHITE) account_draw|=8;
    DCDel(dc);
  }
  TaskMsg(p,NULL,MSG_KEY_DOWN,CH_ESC,1,0);
  TaskMsg(p,NULL,MSG_KEY_UP,CH_ESC,1,0);
}

I64 AccountLight(U8 *path)
{
  I64 inhibit=Fs->win_inhibit,attr=Fs->text_attr;
  CMenu *menu=Fs->cur_menu;
  CTask *worker;
  account_settings=Fs->next_settings;
  account_draw=0;
  DCFill;
  if (!(worker=Spawn(&AccountPen,Fs,"Account pen",-1,Fs))) return 0;
  ExeFile(path);
  while (TaskValidate(worker)) Yield;
  if (HashFind("LightTable",Fs->hash_table,HTT_FUN) &&
      GrPeek(,130,140)==TRANSPARENT) account_draw|=16;
  if (Fs->next_settings==account_settings && Fs->cur_menu==menu &&
      Fs->win_inhibit==inhibit && Fs->text_attr==attr) account_draw|=32;
  return account_draw;
}

I64 AccountPrograms(U8 *path="::/Demo/AcctExample/LightTable.HC")
{
  I64 bits=AccountDirs;
  return bits|AccountLight(path)<<6;
}
