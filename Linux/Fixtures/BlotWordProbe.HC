I64 TransparentBlotProbe()
{
  CDC *img=DCNew(32,3),*dc=DCNew(29,4),*covered=DCNew(29,10);
  CTask *task=CAlloc(sizeof(CTask));
  I64 op,w,x,col,i,y,expected,sample,errors=0;
  I64 saved_z[4];
  U8 copy[32];
  for (i=0;i<96;i++) {
    sample=(i*17)&255;
    if (i%11==0) sample=TRANSPARENT;
    if (i%13==0) sample=0;
    img->body[i]=sample;
  }
  for (op=0;op<3;op++) {
    dc->color=ROP_EQU;
    if (op==1) dc->color=ROP_XOR;
    if (op==2) dc->color=ROP_MONO|BLUE;
    for (w=1;w<=31;w++) {
      img->width=w;
      for (x=-9;x<=9;x++) {
        DCFill(dc,0x53);
        GrBlot(dc,x,1,img);
        for (y=0;y<4;y++)
          for (col=0;col<32;col++) {
            expected=0x53;
            i=col-x;
            if (y && col<dc->width && 0<=i<w) {
              sample=img->body[(y-1)*32+i];
              if (op==2) {
                if (sample) expected=BLUE;
              } else if (sample!=TRANSPARENT) {
                if (op==1) expected^=sample;
                else expected=sample;
              }
            }
            if (dc->body[y*32+col]!=expected) errors++;
          }
      }
    }
  }
  dc->color=ROP_EQU;
  for (x=-9;x<=9;x++) {
    for (i=0;i<32;i++) copy[i]=dc->body[i]=img->body[i];
    for (i=MaxI64(0,x);i<MinI64(dc->width,dc->width+x);i++)
      if (copy[i-x]!=TRANSPARENT) copy[i]=copy[i-x];
    GrBlot(dc,x,0,dc);
    for (i=0;i<32;i++) if (dc->body[i]!=copy[i]) errors++;
  }
  img->width=32;
  covered->win_task=task;
  task->pix_right=28;
  task->pix_bottom=9;
  task->win_z_num=1;
  covered->flags|=DCF_SCRN_BITMAP;
  covered->flags&=~DCF_ON_TOP;
  covered->color=ROP_EQU;
  DCFill(covered,0x53);
  for (i=0;i<4;i++) {
    saved_z[i]=gr.win_z_buf[i];
    gr.win_z_buf[i]=1+(i&1);
  }
  GrBlot(covered,-3,2,img);
  for (i=0;i<4;i++) gr.win_z_buf[i]=saved_z[i];
  for (y=2;y<5;y++)
    for (col=0;col<32;col++) {
      expected=0x53;
      if (col<29 && !((col/8)&1)) {
        sample=img->body[(y-2)*32+col+3];
        if (sample!=TRANSPARENT) expected=sample;
      }
      if (covered->body[y*32+col]!=expected) errors++;
    }
  DCDel(covered);
  DCDel(dc);
  DCDel(img);
  Free(task);
  return errors;
}

U0 BlotWordProbe()
{
  CDC *img=DCNew(32,3),*dc=DCNew(29,4);
  I64 op,w,x,i,y,k,col,expected,left,right,n,errors=0,save_mask,save_bits;
  I64 saved_z[8];
  CTask *task=CAlloc(sizeof(CTask));
  CDC *covered;
  U8 model[32],word[8];
  img->flags|=DCF_NO_TRANSPARENTS;
  for (i=0;i<96;i++) img->body[i]=(i*17)&255;
  img->body[8]=TRANSPARENT;
  save_mask=gr.to_8_colors[0xAA];
  gr.to_8_colors[0xAA]=0x1020304050607080;
  for (op=0;op<3;op++) {
    dc->color=ROP_EQU;
    if (op==1) dc->color=ROP_XOR;
    if (op==2) dc->color=ROP_MONO|0xAA;
    for (w=1;w<=23;w++) {
      img->width=w;
      for (x=-5;x<=9;x++) {
        DCFill(dc,0x53);
        n=GrBlot(dc,x,1,img);
        left=MaxI64(0,x);
        right=MinI64(dc->width,x+w);
        if (n!=(right>left)) errors++;
        for (y=0;y<4;y++)
          for (i=0;i<dc->width_internal;i++) {
            expected=0x53;
            if (y && left<=i<right) {
              expected=img->body[(y-1)*img->width_internal+i-x];
              if (op==1) expected^=0x53;
              if (op==2) expected&=gr.to_8_colors[0xAA]>>(8*(i&7))&255;
            }
            if (dc->body[y*dc->width_internal+i]!=expected) errors++;
          }
      }
    }
  }
  gr.to_8_colors[0xAA]=save_mask;

  // Each destination word sees the writes made by preceding words.
  dc->flags|=DCF_NO_TRANSPARENTS;
  dc->color=ROP_EQU;
  for (x=-7;x<=7;x++) {
    for (i=0;i<32;i++) model[i]=dc->body[i]=i+1;
    left=MaxI64(0,x);
    right=MinI64(dc->width,dc->width+x);
    for (i=left;i<right;) {
      n=MinI64(8-(i&7),right-i);
      for (k=0;k<n;k++) word[k]=model[i+k-x];
      for (k=0;k<n;k++) model[i+k]=word[k];
      i+=n;
    }
    GrBlot(dc,x,0,dc);
    for (i=0;i<32;i++) if (dc->body[i]!=model[i]) errors++;
  }

  img->width=16;
  DCFill(dc,0x53);
  save_bits=gr.to_8_bits[0x3F];
  gr.to_8_bits[0x3F]|=0xFF00000000000000;
  GrBlot(dc,6,0,img);
  gr.to_8_bits[0x3F]=save_bits;
  for (col=0;col<32;col++) {
    expected=0x53;
    if (6<=col<22 && col!=7) expected=img->body[col-6];
    if (dc->body[col]!=expected) errors++;
  }
  covered=DCNew(29,10);
  covered->win_task=task;
  task->pix_right=28;
  task->pix_bottom=9;
  task->win_z_num=1;
  covered->flags|=DCF_SCRN_BITMAP;
  covered->flags&=~DCF_ON_TOP;
  covered->color=ROP_EQU;
  DCFill(covered,0x53);
  for (k=0;k<8;k++) {
    i=(k/4)*TEXT_COLS+(k&3);
    saved_z[k]=gr.win_z_buf[i];
    gr.win_z_buf[i]=((k^(k/4))&1)+1;
  }
  img->width=25;
  GrBlot(covered,3,7,img);
  for (k=0;k<8;k++)
    gr.win_z_buf[(k/4)*TEXT_COLS+(k&3)]=saved_z[k];
  for (y=7;y<10;y++)
    for (i=0;i<32;i++) {
      expected=0x53;
      if (3<=i<28 && !((i/8^y/8)&1))
        expected=img->body[(y-7)*img->width_internal+i-3];
      if (covered->body[y*covered->width_internal+i]!=expected) errors++;
    }
  covered->win_task=dc->win_task;
  DCDel(covered);
  Free(task);
  img->width=32;
  DCDel(img);
  DCDel(dc);
  "Transparent blot errors %d\n",TransparentBlotProbe;
  "Opaque blot errors %d\n",errors;
}
BlotWordProbe;
