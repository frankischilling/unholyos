// Separate checks for Terry A. Davis's Adam/Gr/GrDC.HC.
// Keep guards on both sides of each color and depth buffer.
U8 *df_color,*df_depth;
I64 df_meta[5];

U0 DFRun()
{
  CDC *dc=DCNew(1,1);
  U8 *body=dc->body;
  I64 i=0,w,h,shift,width_internal=dc->width_internal;
  I64 cases=2*66*4,colors=208,depths=800;

  df_color=MAlloc(cases*colors);
  df_depth=MAlloc(cases*depths);
  MemSet(df_color,0xA5,cases*colors);
  MemSet(df_depth,0x5A,cases*depths);
  df_meta[0]=&DCFill;
  df_meta[1]=&DCClear;
  df_meta[2]=&DCDepthBufRst;
  df_meta[3]=!DCDepthBufRst(dc);
  df_meta[4]=0;
  for (h=1;h<=3;h+=2)
    for (w=0;w<=65;w++)
      for (shift=1;shift<=4;shift++) {
        dc->height=h;
        dc->width_internal=w;
        dc->body=df_color+i*colors+shift;
        dc->depth_buf=df_depth+i*depths+shift;
        if (shift==1)
          DCClear(dc);
        else if (shift==2)
          DCFill(dc);
        else
          DCFill(dc,0xF0E1D200+(i&255));
        if (DCDepthBufRst(dc)==dc->depth_buf)
          df_meta[4]++;
        i++;
      }
  dc->body=body;
  dc->depth_buf=NULL;
  dc->width_internal=width_internal;
  dc->height=1;
  DCDel(dc);
  "  DFFILLS %X %X %X\n",df_color,df_depth,df_meta;
}

DFRun;
