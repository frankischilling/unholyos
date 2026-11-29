I64 wp_calls,wp_context;
U0 (*wp_saved)(CTask *task);

U0 WPDrawing(CTask *task)
{
  wp_calls++;
  if (task==Fs && task==sys_winmgr_task && task==sys_task_being_scrn_updated)
    wp_context++;
  TextChar(task,FALSE,0,0,0x1E57);
}

U0 WallPaperProbe()
{
  I64 calls,bits=0;
  wp_calls=wp_context=0;
  wp_saved=gr.fp_wall_paper;
  gr.fp_wall_paper=&WPDrawing;
  Refresh(4);
  if (wp_calls && wp_context==wp_calls)
    bits|=1;
  if (gr.text_base[0]==0x1E57)
    bits|=2;
  gr.fp_wall_paper=NULL;
  calls=wp_calls;
  Refresh(3);
  if (calls==wp_calls && gr.text_base[0]!=0x1E57)
    bits|=4;
  gr.fp_wall_paper=wp_saved;
  Refresh(2);
  "Wallpaper hook %X\n",bits;
}

WallPaperProbe;
