// Exercise the nested rows in Terry A. Davis's GrFloodFillRay.
U8 *fb_rows;

U0 FloodBranches()
{
  CDC *dc=DCNew(40,18);
  CTask *task=CAlloc(sizeof(CTask)),*owner=dc->win_task;
  I64 flags=dc->flags,i,x,y,j,k,*out;
  I32 *db;
  Bool screen,invert;
  task->pix_left=8;
  task->pix_right=39;
  task->pix_top=1;
  task->pix_bottom=16;
  task->scroll_x=-3;
  task->scroll_y=2;
  task->scroll_z=2;
  fb_rows=CAlloc(256*3616);
  DCDepthBufAlloc(dc);
  for (i=0;i<256;i++) {
    screen=ToBool(i&64);
    invert=ToBool(i&32);
    dc->flags=flags;
    dc->win_task=owner;
    if (screen) {
      dc->flags|=DCF_SCRN_BITMAP|DCF_ON_TOP;
      dc->win_task=task;
    }
    dc->color=4;
    dc->color2=0x05060708;
    MemSet(dc->body,4,720);
    db=dc->depth_buf;
    for (j=0;j<720;j++) db[j]=9;
    for (y=1;y<=16;y++)
      for (x=8;x<40;x++) {
        j=y*40+x;
        k=x*5+y*3+(i&31);
        if (!(y&3) || (k&15)<9 || x==8+(i&31)) {
          if (invert && k&1)
            dc->body[j]=9;
          else
            dc->body[j]=15;
        }
        if (y!=8 && !(k%11)) db[j]=1;
      }
    if (!(i&128)) db=NULL;
    x=8+(i&31);
    y=8;
    if (screen) {
      x-=task->pix_left+task->scroll_x;
      y-=task->pix_top+task->scroll_y;
    }
    out=fb_rows+i*3616;
    out[0]=GrFloodFill(dc,x,y,invert,4,db);
    out[1]=dc->color2;
    MemCpy(out+2,dc->body,720);
    MemCpy(out+92,dc->depth_buf,2880);
  }
  dc->flags=flags;
  dc->win_task=owner;
  DCDel(dc);
  Free(task);
  "FBROWS %X %X %X\n",fb_rows,&GrFloodFill,&GrFloodFillRay;
}
