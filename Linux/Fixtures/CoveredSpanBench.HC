// The host uploads these same bytes to both kernels. Only the span calls
// are timed; reset, coverage setup and exact buffer comparisons are outside.
#define CSP_MODES 3
#define CSP_SAMPLES 5
#define CSP_WIDTH 125
#define CSP_HEIGHT 117
#define CSP_CALLS 8192
CDC *csp_dc[CSP_MODES];
I64 csp_times[CSP_MODES*CSP_SAMPLES],csp_counts[CSP_MODES+1];

I64 CSPDraw(CDC *dc,I64 mode,I64 *elapsed)
{
  CTask *task=CAlloc(sizeof(CTask)),*old_task=dc->win_task;
  I64 old_flags=dc->flags,flags=GetRFlags,i,x,y,a,b,z,n=0;
  U16 saved[16*15];
  F64 start;
  DCFill(dc,BLUE);
  DCDepthBufRst(dc);
  task->pix_left=3; task->pix_right=123;
  task->pix_top=2; task->pix_bottom=115;
  task->win_z_num=1;
  dc->win_task=task;
  dc->flags|=DCF_SCRN_BITMAP;
  CLI
  for (y=0;y<15;y++)
    for (x=0;x<16;x++) {
      saved[y*16+x]=gr.win_z_buf[y*TEXT_COLS+x];
      gr.win_z_buf[y*TEXT_COLS+x]=1;
      if (mode && (x^y)&1)
        gr.win_z_buf[y*TEXT_COLS+x]=2;
    }
  start=tS;
  for (i=0;i<CSP_CALLS;i++) {
    z=255-((i>>7)&63)*4;
    dc->color=i&15;
    if (i&16)
      dc->color|=ROP_MONO;
    a=-(i&7); b=125+(i&7);
    if (mode==2) {
      a=(i>>2)%100-3;
      b=a+(i&15);
    }
    if (i&1)
      n+=GrHLine(dc,b,a,(i>>1)%114,z+8,z);
    else
      n+=GrVLine(dc,(i>>1)%121,b,a,z+8,z);
  }
  *elapsed=ToI64((tS-start)*1000000);
  for (y=0;y<15;y++)
    for (x=0;x<16;x++)
      gr.win_z_buf[y*TEXT_COLS+x]=saved[y*16+x];
  SetRFlags(flags);
  dc->win_task=old_task;
  dc->flags=old_flags;
  Free(task);
  return n;
}

U0 CSPRun()
{
  CDC *scratch=DCNew(CSP_WIDTH,CSP_HEIGHT);
  I64 mode,sample,n,unused,bytes=scratch->width_internal*scratch->height;
  Bool good=TRUE;
  DCDepthBufAlloc(scratch);
  for (mode=0;mode<CSP_MODES;mode++) {
    csp_dc[mode]=DCNew(CSP_WIDTH,CSP_HEIGHT);
    DCDepthBufAlloc(csp_dc[mode]);
    // Untimed warm-up also provides the expected complete buffers.
    csp_counts[mode]=CSPDraw(csp_dc[mode],mode,&unused);
  }
  for (sample=0;sample<CSP_SAMPLES;sample++)
    for (mode=0;mode<CSP_MODES;mode++) {
      n=CSPDraw(scratch,mode,&csp_times[mode*CSP_SAMPLES+sample]);
      good=good && n==csp_counts[mode] &&
        !MemCmp(scratch->body,csp_dc[mode]->body,bytes) &&
        !MemCmp(scratch->depth_buf,csp_dc[mode]->depth_buf,bytes*4);
    }
  DCDel(scratch);
  csp_counts[CSP_MODES]=good;
  "CSPRESULT %X %X %X\n",csp_dc,csp_times,csp_counts;
}

CSPRun;
