U0 RectProbe()
{
  CDC *dc=DCNew(23,17),*large;
  I64 x,w,i,y,left,right,op,n,expected,errors=0;
  I64 save_color,save_z[4],hits=0,seed=Fs->rand_seed,after,row_ink[4];
  U32 flags=Fs->task_flags;
  CTask *task=CAlloc(sizeof(CTask)),*old_task=dc->win_task;
  F64 start;
  for (op=0;op<3;op++) {
    dc->color=ROPF_DITHER|(14<<16)|6;
    if (op==1) dc->color|=ROP_XOR;
    if (op==2) dc->color|=ROP_MONO;
    for (x=-3;x<10;x++)
      for (w=1;w<=24;w++) {
        DCFill(dc,0x81);
        n=GrRect(dc,x,1,w,2);
        left=MaxI64(0,x);
        right=MinI64(23,x+w);
        if (n!=MaxI64(0,right-left)*2) errors++;
        for (y=0;y<4;y++)
          for (i=0;i<dc->width_internal;i++) {
            expected=0x81;
            if (1<=y<=2 && left<=i<right) {
              if ((i^y)&1) expected=14; else expected=6;
              if (op==1) expected^=0x81;
            }
            if (dc->body[y*dc->width_internal+i]!=expected) errors++;
          }
      }
  }

  save_color=gr.to_8_colors[0xAE];
  gr.to_8_colors[0xAE]=0x7867564534231201;
  dc->color=0xAE;
  DCFill(dc,0);
  GrRect(dc,2,0,15,1);
  gr.to_8_colors[0xAE]=save_color;
  if (dc->body(U64 *)[0]!=0x7867564534230000 ||
      dc->body(U64 *)[1]!=0x7867564534231201 || dc->body[16]!=1) errors++;

  Seed(0x12345678);
  for (y=0;y<4;y++)
    if (RandU16<32768) row_ink[y]=14; else row_ink[y]=6;
  RandU16;
  after=Fs->rand_seed;
  Seed(0x12345678);
  dc->color=ROPF_PROBABILITY_DITHER|ROP_XOR|(14<<16)|6;
  dc->dither_probability_u16=32768;
  DCFill(dc,0x81);
  n=GrRect(dc,5,1,16,4);
  if (n!=64 || Fs->rand_seed!=after) errors++;
  Fs->rand_seed=seed;
  Fs->task_flags=(Fs->task_flags&~(1<<TASKf_NONTIMER_RAND))|
                 (flags&(1<<TASKf_NONTIMER_RAND));
  for (y=0;y<4;y++)
    for (i=0;i<dc->width_internal;i++) {
      expected=0x81;
      if (5<=i<21) expected^=row_ink[y];
      if (dc->body[(y+1)*dc->width_internal+i]!=expected) errors++;
    }

  dc->win_task=task;
  task->pix_right=22;
  task->pix_bottom=16;
  task->win_z_num=1;
  dc->flags|=DCF_SCRN_BITMAP;
  dc->flags&=~DCF_ON_TOP;
  for (i=0;i<2;i++) {
    save_z[i]=gr.win_z_buf[i];
    save_z[2+i]=gr.win_z_buf[TEXT_COLS+i];
    gr.win_z_buf[i]=i+1;
    gr.win_z_buf[TEXT_COLS+i]=2-i;
  }
  DCFill(dc,0);
  dc->color=RED;
  n=GrRect(dc,2,7,12,3);
  for (i=0;i<2;i++) {
    gr.win_z_buf[i]=save_z[i];
    gr.win_z_buf[TEXT_COLS+i]=save_z[2+i];
  }
  dc->win_task=old_task;
  dc->flags&=~DCF_SCRN_BITMAP;
  for (y=6;y<=10;y++)
    for (i=0;i<16;i++) {
      expected=0;
      if (y==7 && 2<=i<8 || 8<=y<=9 && 8<=i<14) expected=RED;
      if (dc->body[y*dc->width_internal+i]!=expected) errors++;
    }
  if (n!=18) errors++;
  DCDel(dc);
  Free(task);

  large=DCNew(640,480);
  large->color=ROPF_DITHER|ROP_XOR|(15<<16)|7;
  start=tS;
  for (i=0;i<32;i++)
    hits+=GrRect(large,1,1,638,478);
  "32 rectangle fills in %d us\n",ToI64(1000000*(tS-start));
  if (hits!=32*638*478) errors++;
  DCDel(large);
  "Rectangle errors %d\n",errors;
}
RectProbe;
