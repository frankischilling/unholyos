CTask *pixel_bounds_tasks[2],*pixel_bounds_click_task;

U0 PixelBoundsExtend(CCtrl *c)
{
  c->win_task->pix_right=319;
}

U0 PixelBoundsClick(CCtrl *c,I64 x,I64 y,Bool down)
{
  no_warn x,y;
  if (down)
    pixel_bounds_click_task=c->win_task;
}

U0 PixelBoundsWindow(I64 upper)
{
  CDoc *doc=DocNew;
  CCtrl *c=CAlloc(sizeof(CCtrl));
  I64 ch;
  DocPrint(doc,"Pixel bounds window\n");
  Fs->put_doc=Fs->display_doc=doc;
  Fs->display_flags|=1<<DISPLAYf_SHOW;
  Fs->win_inhibit=WIF_FOCUS_TASK_MS_L_D;
  if (upper)
    WinHorz(3,32);
  else
    WinHorz(26,55);
  WinVert(6,23);
  c->win_task=Fs;
  c->type=CTRLT_GENERIC;
  c->flags=CTRLF_SHOW;
  c->left=284-Fs->pix_left;
  c->right=298-Fs->pix_left;
  c->top=18;
  c->bottom=34;
  c->left_click=&PixelBoundsClick;
  if (upper)
    c->update_derived_vals=&PixelBoundsExtend;
  QueIns(c,Fs->last_ctrl);
  WinToTop;
  pixel_bounds_tasks[upper]=Fs;
  while (TRUE) {
    GetMsg(&ch,,1<<MSG_KEY_DOWN);
    if (upper && ch=='b')
      sys_focus_task=pixel_bounds_tasks[0];
  }
}

U0 PixelBoundsStart()
{
  Spawn(&PixelBoundsWindow,0,"Lower pixel bounds",0,Fs);
  while (!pixel_bounds_tasks[0])
    Yield;
  Spawn(&PixelBoundsWindow,1,"Upper pixel bounds",0,Fs);
}

U0 PixelBoundsAddresses()
{
  MemSet(pixel_bounds_tasks,0,sizeof(pixel_bounds_tasks));
  pixel_bounds_click_task=NULL;
  "\n  WPB %X %X %X\n",pixel_bounds_tasks,&pixel_bounds_click_task,&sys_focus_task;
}
