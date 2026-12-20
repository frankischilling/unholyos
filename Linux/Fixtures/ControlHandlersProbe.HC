// HolyC callbacks in Terry A. Davis's Adam/Ctrls/CtrlsA.HC.
U0 ControlHandlersProbe()
{
  CTask *task=CAlloc(sizeof(CTask));
  CCtrl *c=CAlloc(sizeof(CCtrl));
  CWinScroll *s=&task->horz_scroll;
  CViewAngles *v=CAlloc(sizeof(CViewAngles));
  CDC *dc=DCNew(128,128);
  I64 bits=0,i;
  U64 h=1;

  if (fp_update_ctrls==&CtrlsUpdate && WIN_SCROLL_SIZE==8 &&
        WIN_SCROLL_BORDER_BONUS==4 && VIEWANGLES_RANGE==48)
    bits|=1;
  QueInit(&task->next_ctrl);
  QueIns(c,task->last_ctrl);
  c->win_task=task;
  c->left=5; c->right=10; c->top=15; c->bottom=20;
  task->pix_left=17; task->pix_top=23;
  CtrlsUpdate(task);
  if (CtrlInsideRect(c,gr.pan_text_x+22,gr.pan_text_y+38) &&
        CtrlInsideRect(c,gr.pan_text_x+27,gr.pan_text_y+43) &&
        !CtrlInsideRect(c,gr.pan_text_x+28,gr.pan_text_y+43) &&
        !CtrlInside(c,c->scrn_left,c->scrn_top))
    bits|=2;
  c->flags=CTRLF_SHOW|CTRLF_BORDER;
  CtrlsUpdate(task);
  if (c->scrn_left==gr.pan_text_x+22-FONT_WIDTH &&
        c->scrn_bottom==gr.pan_text_y+43-FONT_HEIGHT &&
        CtrlInside(c,c->scrn_right,c->scrn_bottom))
    bits|=4;
  task->pix_width=128; task->pix_height=128;
  task->border_attr=3;
  c->state=s;
  c->type=CTRLT_WIN_HSCROLL;
  c->update_derived_vals=&WinDerivedScrollValsUpdate;
  s->min=5; s->max=4; s->pos=8;
  WinDerivedScrollValsUpdate(c);
  if (s->min==5 && s->max==5 && s->pos==5 && s->color==0x3C &&
        c->left==gr.pan_text_x+4 && c->right==c->left+7)
    bits|=8;
  s->max=20;
  LeftClickHWinScroll(c,68,0,TRUE);
  if (s->pos==13 && Bt(&s->flags,WSSf_SET_TO_POS) && c->flags&CTRLF_CLICKED)
    bits|=16;
  c->type=CTRLT_WIN_VSCROLL;
  LeftClickVWinScroll(c,0,132,FALSE);
  if (s->pos==20 && !(c->flags&CTRLF_CLICKED) && c->top==gr.pan_text_y+132)
    bits|=32;
  s->flags=0;
  WheelChangeWinScroll(c,-19);
  if (s->pos==5 && Bt(&s->flags,WSSf_SET_TO_POS) && c->top==gr.pan_text_y+4)
    bits|=64;
  c->left=c->top=0; c->right=c->bottom=7;
  DCFill(dc,WHITE);
  DrawWinScroll(dc,c);
  if (dc->body[0]==12 && dc->body[258]==3)
    bits|=128;
  c->flags|=CTRLF_CLICKED;
  DrawWinScroll(dc,c);
  if (dc->body[0]==3 && dc->body[258]==12)
    bits|=256;
  c->state=v; c->type=CTRLT_VIEWING_ANGLES;
  c->update_derived_vals=&UpdateDerivedViewAnglesCtrl;
  v->sx=7; v->sy=-5; v->sz=50;
  UpdateDerivedViewAnglesCtrl(c);
  if (v->sx==6 && !v->sy && v->sz==47 && c->left==37 && c->top==36 &&
        c->right==128 && c->bottom==128)
    bits|=512;
  LeftClickViewAngles(c,80,63,TRUE);
  // The first update clamps Z to 47. The click updates all three axes again.
  if (v->sx==6 && v->sy==18 && v->sz==46)
    bits|=1024;
  v->cbd=BLUE; v->cbg=LTBLUE; v->cfg=BLACK;
  v->cx=LTGREEN; v->cy=GREEN; v->cz=LTGREEN;
  DCFill(dc,WHITE);
  DrawViewAnglesCtrl(dc,c);
  if (dc->body[36*128+37]==BLUE && dc->body[38*128+39]==LTBLUE)
    bits|=2048;
  for (i=0;i<128*128;i++)
    h=h*33+dc->body[i];
  DCDel(dc);
  QueRem(c);
  Free(v);
  Free(c);
  Free(task);
  "Control handlers %X %X DONE\n",bits,h;
}
ControlHandlersProbe;
