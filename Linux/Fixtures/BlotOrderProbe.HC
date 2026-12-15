I64 BlotOverlap()
{
  CDC *dc=DCNew(29,4);
  I64 opaque,op,x,i,j,k,n,sample,errors=0;
  U8 pixels[128],word[8];

  for (opaque=0;opaque<=1;opaque++) {
    if (opaque) dc->flags|=DCF_NO_TRANSPARENTS;
    for (op=0;op<3;op++) {
      dc->color=ROP_EQU;
      if (op==1) dc->color=ROP_XOR;
      if (op==2) dc->color=ROP_MONO|0x56;
      for (x=-10;x<=10;x++) {
        for (i=0;i<128;i++) {
          sample=(i*37+3)&255;
          if (!(i%7)) sample=TRANSPARENT;
          if (!(i%11)) sample=0;
          pixels[i]=dc->body[i]=sample;
        }
        for (j=0;j<4;j++)
          for (i=MaxI64(0,x);i<MinI64(29,29+x);i+=n) {
            n=1;
            if (opaque) n=MinI64(8-(i&7),MinI64(29,29+x)-i);
            for (k=0;k<n;k++) word[k]=pixels[32*j+i+k-x];
            for (k=0;k<n;k++) {
              sample=word[k];
              if (op==2) {
                if (opaque) pixels[32*j+i+k]=sample&0x56;
                else if (sample) pixels[32*j+i+k]=0x56;
              } else if (opaque || sample!=TRANSPARENT) {
                if (op==1) pixels[32*j+i+k]^=sample;
                else pixels[32*j+i+k]=sample;
              }
            }
          }
        GrBlot(dc,x,0,dc);
        if (MemCmp(pixels,dc->body,128)) errors++;
      }
    }
  }
  DCDel(dc);
  return errors;
}

I64 BlotGuard()
{
  CDC *dc=DCNew(16,1),*img=DCNew(24,1);
  I64 i,flags,lo,hi,side,errors=0;
  U8 *body=img->body;

  for (i=0;i<24;i++) body[i]=i+1;
  img->flags|=DCF_NO_TRANSPARENTS;
  img->body=body+8;
  img->width=img->width_internal=8;
  flags=GetRFlags;
  CLI
  lo=gr.to_8_bits[7];
  hi=gr.to_8_bits[248];
  for (side=0;side<2;side++) {
    MemSet(dc->body,0,16);
    if (side) gr.to_8_bits[248]=0;
    else gr.to_8_bits[7]=0;
    GrBlot(dc,3,0,img);
    gr.to_8_bits[7]=lo;
    gr.to_8_bits[248]=hi;
    for (i=0;i<16;i++)
      if (i<3 && side || i>=11 && !side) {
        if (dc->body[i]) errors++;
      } else if (dc->body[i]!=body[i+5]) errors++;
  }
  SetRFlags(flags);
  img->body=body;
  img->width=img->width_internal=24;
  DCDel(img);
  DCDel(dc);
  return errors;
}

I64 BlotHits()
{
  CDC *dc=DCNew(37,2),*img=DCNew(39,2);
  I64 x,i,j,bg,hits,sample,errors=0;
  U8 pixels[80];

  dc->color=ROP_COLLISION;
  for (i=0;i<80;i++) {
    img->body[i]=i*17;
    if (!(i%7)) img->body[i]=TRANSPARENT;
    pixels[i]=dc->body[i]=i*43;
    if (!(i%5)) pixels[i]=dc->body[i]=TRANSPARENT;
  }
  for (bg=0;bg<=255;bg+=17) {
    dc->bkcolor=bg;
    for (x=-18;x<=18;x++) {
      hits=dc->collision_cnt=17;
      for (j=0;j<2;j++)
        for (i=MaxI64(0,x);i<MinI64(37,39+x);i++) {
          sample=pixels[j*40+i];
          if (sample!=bg && sample!=TRANSPARENT &&
                img->body[j*40+i-x]!=TRANSPARENT) hits++;
        }
      GrBlot(dc,x,0,img);
      if (dc->collision_cnt!=hits || MemCmp(pixels,dc->body,80)) errors++;
    }
  }
  DCDel(img);
  DCDel(dc);
  return errors;
}

I64 BlotCovered()
{
  CDC *dc=DCNew(24,10),*img=DCNew(19,3);
  CTask *task=CAlloc(sizeof(CTask)),*old_task=dc->win_task;
  I64 i,j,k,x,y,after,flags,old_flags=dc->flags,errors=0,seed=Fs->rand_seed;
  U32 task_flags=Fs->task_flags;
  U16 saved[6];
  U8 pixels[240];

  dc->win_task=task;
  task->win_z_num=1;
  task->pix_right=23;
  task->pix_bottom=9;
  dc->flags|=DCF_SCRN_BITMAP|DCF_LOCATE_NEAREST|DCF_RECORD_EXTENTS;
  dc->flags&=~DCF_ON_TOP;
  dc->cur_x=5;
  dc->cur_y=7;
  dc->nearest_dist=dc->min_x=dc->min_y=999;
  dc->max_x=dc->max_y=-1;
  dc->color=ROPF_PROBABILITY_DITHER|ROP_XOR|(RED<<16)|BLUE;
  dc->dither_probability_u16=32768;
  MemSet(dc->body,0x33,240);
  MemSet(pixels,0x33,240);
  Seed(12345);
  for (j=0;j<3;j++)
    for (i=0;i<19;i++) {
      x=i+3;
      y=j+7;
      k=BLUE+i;
      if (!(i%3)) k=TRANSPARENT;
      img->body[j*24+i]=k;
      if (k!=TRANSPARENT && !((x/8^y/8)&1)) {
        if (RandU16<32768) k=RED;
        pixels[y*24+x]^=k;
      }
    }
  after=Fs->rand_seed;
  Seed(12345);
  flags=GetRFlags;
  CLI
  for (i=0;i<6;i++) {
    k=i/3*TEXT_COLS+i%3;
    saved[i]=gr.win_z_buf[k];
    gr.win_z_buf[k]=1+(i&1);
  }
  GrBlot(dc,3,7,img);
  for (i=0;i<6;i++) gr.win_z_buf[i/3*TEXT_COLS+i%3]=saved[i];
  SetRFlags(flags);
  if (Fs->rand_seed!=after) errors++;
  Fs->rand_seed=seed;
  Fs->task_flags=(Fs->task_flags&~(1<<TASKf_NONTIMER_RAND))|
                 (task_flags&(1<<TASKf_NONTIMER_RAND));
  if (MemCmp(pixels,dc->body,240)) errors++;
  if (dc->nearest_dist || dc->min_x!=3 || dc->max_x!=21 ||
      dc->min_y!=7 || dc->max_y!=9) errors++;
  dc->flags=old_flags;
  dc->win_task=old_task;
  DCDel(img);
  DCDel(dc);
  Free(task);
  return errors;
}

I64 BlotDiff()
{
  CDC *base=DCNew(24,6),*update=DCNew(13,5),*patch;
  I64 x,y,errors=0;

  DCFill(base,BLUE);
  DCFill(update,BLUE);
  update->flags|=DCF_NO_TRANSPARENTS;
  update->body[18]=RED;
  update->body[58]=GREEN;
  // A change in the base uses its own stride for the left bound.
  base->body[49]=YELLOW;
  patch=DCDiff(base,update);
  if (patch && patch->x0==1 && patch->y0==1 &&
      patch->width==10 && patch->height==3) {
    for (y=0;y<3;y++)
      for (x=0;x<10;x++)
        if (GrPeek0(patch,x,y)!=GrPeek0(update,x+1,y+1)) errors++;
  } else errors++;
  DCDel(patch);
  // The bottom scan starts at each allocation's end.
  base->body[143]=RED;
  patch=DCDiff(base,update);
  if (!patch || patch->y0!=1 || patch->height!=4) errors++;
  DCDel(patch);
  DCDel(base);
  DCDel(update);
  return errors;
}

"Blot order %d %d %d %d %d DONE\n",BlotOverlap,BlotGuard,BlotHits,BlotCovered,BlotDiff;
