// GrBlot, Adam/Gr/GrBitMap.HC by Terry A. Davis.
// Vary both row pitches and the low address bits. Include the storage
// on both sides of each view so the edge masks affect the comparison.
I64 BlotPacked()
{
  // Rows from the original guest. Each row covers the destination, source,
  // extents, return values with collision counts, and final random seed.
  static I64 want[80]={
    0xC6E5BFB3BCB108DF,0xF221161157400000,0xFC3E856EECB3AF60,
    0x818BD15E3EBFF900,0x0,
    0x1E7A10AB9E155B4A,0xF221161157400000,0xFC3E856EECB3AF60,
    0x818BD15E3EBFF900,0x0,
    0x9C6DD4485BD51BFD,0xF221161157400000,0xFC3E856EECB3AF60,
    0x818BD15E3EBFF900,0x0,
    0xB1753FBA67CC8D50,0xF221161157400000,0xFC3E856EECB3AF60,
    0x818BD15E3EBFF900,0x0,
    0x8411096578EA9665,0xF221161157400000,0xFC3E856EECB3AF60,
    0x818BD15E3EBFF900,0x0,
    0x5996008E7C3BAF83,0xF221161157400000,0xFC3E856EECB3AF60,
    0x3DD96DDAD8D9F900,0xC00472B48825000,
    0xF475C8C9F0886E07,0xF221161157400000,0xFC3E856EECB3AF60,
    0x8B6C3787AA14F900,0x78460FC8DAB0B280,
    0xD50D547FDFCA61D,0xF221161157400000,0xFC3E856EECB3AF60,
    0x2F86207398D9F900,0xC00472B48825000,
    0xF221161157400000,0xF221161157400000,0xFC3E856EECB3AF60,
    0xFB0055E4FC8B407E,0xC00472B48825000,
    0x3EA623C81AF59712,0xF221161157400000,0xA60EEF7672D844,
    0xA8D0E31F826FF900,0xC00472B48825000,
    0x4FFF1458C98472D8,0xF221161157400000,0x5521E7BDA3809160,
    0x846D87B80CFF900,0xC00472B48825000,
    0xAA8F24E759DF3EF9,0xF221161157400000,0x5521E7BDA3809160,
    0x846D87B80CFF900,0xC00472B48825000,
    0xF221161157400000,0xF221161157400000,0x5521E7BDA3809160,
    0x63C68D662F2479F2,0xC00472B48825000,
    0x3C29BAEE19EF9B3F,0xF221161157400000,0xD854FBBC2CDCE2C0,
    0x818BD15E3EBFF900,0xC00472B48825000,
    0x69D8B7984792CE89,0xF221161157400000,0xEDDFC58A7318CB00,
    0x818BD15E3EBFF900,0xC00472B48825000,
    0xF221161157400000,0xF221161157400000,0xFC3E856EECB3AF60,
    0x7F625B72BD3A56D8,0xC00472B48825000};
  I64 mask=0;
  CDC *dc=DCNew(31,9),*img=DCNew(26,6);
  // Keep repeated writes off heap pages that can also hold executable code.
  U8 *out=dc->body,*in=img->body,buf[1024];
  U8 pattern[1280],*row;
  I64 checks[256],step=1,slot;
  CTask *task=CAlloc(sizeof(CTask)),*old=dc->win_task;
  I64 i,j,k,a,b,x,y,m,r,h,s,d,g,flags,lo,hi;
  U16 saved[8];
  I64 seed=Fs->rand_seed,f=Fs->task_flags,random;
  // The input repeats every 256 bytes. Reuse the starting bytes and
  // the hash of an untouched half without skipping any drawing calls.
  for (i=0;i<1280;i++) pattern[i]=i*43;
  for (i=0;i<512;i++) step*=31;
  for (i=0;i<256;i++) {
    h=0;
    for (j=0;j<512;j++) h=h*31+pattern[i+j];
    checks[i]=h;
  }
  dc->bkcolor=BLUE;
  task->pix_right=30;
  task->pix_bottom=8;
  task->win_z_num=7;
  dc->win_task=task;
  img->flags=DCF_NO_TRANSPARENTS;
  // Opaque copies, rectangles, spans, text, then transparent copies.
  for (m=0;m<16;m++) {
    h=s=d=g=random=0;
    for (a=0;a<8;a++)
      for (b=0;b<8;b++)
        for (k=0;k<8;k++) {
          // 43*131 is 1 modulo 256.
          slot=((a*17+b*7+k)*131)&255;
          row=pattern+slot;
          MemCpy(buf,row,1024);
          dc->body=buf+64+a;
          img->body=buf+512+b;
          if (m==1) img->body=buf+56+b;
          if (m==2) img->body=buf+72+b;
          dc->width_internal=31+((b+k)&7);
          img->width_internal=26+((a+k)&7);
          dc->flags=DCF_RECORD_EXTENTS|DCF_LOCATE_NEAREST;
          dc->cur_x=12;
          dc->cur_y=-17;
          dc->min_x=dc->min_y=dc->nearest_dist=I64_MAX;
          dc->max_x=dc->max_y=I64_MIN;
          if (m==3 || m==6 || m==11 || m==14) dc->flags|=DCF_SCRN_BITMAP;
          dc->color=RED;
          if ((a+b)%3==1) dc->color=ROP_MONO|YELLOW;
          if ((a+b)%3==2) dc->color=ROP_XOR|GREEN;
          x=k;
          if (b&1) x-=8;
          if (a&4) x+=8;
          y=(a+b)%6-2;
          dc->collision_cnt=0;
          if (m>=5) {
            Seed(28543+b);
            if (m==6) dc->color|=ROPF_PROBABILITY_DITHER|(CYAN<<16);
            if (m==7) dc->color|=ROPF_DITHER|(BROWN<<16);
            if (m==8 || m==12 || m==15) dc->color=ROP_COLLISION;
            dc->dither_probability_u16=23741;
          }
          flags=GetRFlags;
          CLI
          if (m==3 || m==6 || m==11 || m==14)
            for (i=0;i<8;i++) {
              j=i/4*TEXT_COLS+(i&3);
              saved[i]=gr.win_z_buf[j];
              gr.win_z_buf[j]=7+((i^k)&1);
            }
          if (m==4) {
            lo=gr.to_8_bits[7];
            hi=gr.to_8_bits[248];
            gr.to_8_bits[7]=0;
            gr.to_8_bits[248]=0xFF0000;
          }
          if (m>=13) {
            img->flags=0;
            r=GrBlot(dc,x,y,img);
          } else if (m>=10)
            r=GrPutChar(dc,x,y,' '+a*16+b);
          else if (m<5)
            r=GrBlot(dc,x,y,img);
          else if (m<9)
            r=GrRect(dc,x,y,26,6);
          else {
            r=GrHLine(dc,x+20,x,y+3);
            r=r*31+GrVLine(dc,x+6,y+7,y);
          }
          if (m==3 || m==6 || m==11 || m==14)
            for (i=0;i<8;i++)
              gr.win_z_buf[i/4*TEXT_COLS+(i&3)]=saved[i];
          if (m==4) {
            gr.to_8_bits[7]=lo;
            gr.to_8_bits[248]=hi;
          }
          SetRFlags(flags);
          s=s*31+dc->nearest_dist+dc->min_x*7+dc->max_x*13+
                 dc->min_y*17+dc->max_y;
          g=g*31+r*65536+dc->color+dc->collision_cnt;
          if (m>=5) random=random*31+Fs->rand_seed;
          if (MemCmp(buf,row,512))
            for (i=0;i<512;i++) h=h*31+buf[i];
          else
            h=h*step+checks[slot];
          if (MemCmp(buf+512,row+512,512))
            for (i=512;i<1024;i++) d=d*31+buf[i];
          else
            d=d*step+checks[slot];
        }
    i=5*m;
    if (h==want[i] && d==want[i+1] && s==want[i+2] &&
        g==want[i+3] && random==want[i+4])
      Bts(&mask,m);
  }
  Fs->rand_seed=seed;
  LBEqu(&Fs->task_flags,TASKf_NONTIMER_RAND,Bt(&f,TASKf_NONTIMER_RAND));
  dc->body=out;
  img->body=in;
  dc->width_internal=img->width_internal=32;
  dc->win_task=old;
  dc->flags=0;
  DCDel(dc);
  DCDel(img);
  Free(task);
  return mask;
}

// Vertical scans start at the two ends of each allocation. GrPeek0 can
// see bytes beyond the base width while scanning a column.
I64 DiffPacked()
{
  static I64 want[15]={
    0x45A82827C6ACADBE,0xEEC5872AD61110B4,0xB0C2837C55572820,
    0x45A82827C6ACADBE,0x8B95B1F5DC6262A4,0x1CE49508A023C9A0,
    0x45A82827C6ACADBE,0x8B95B1F5DC6262A4,0x1CE49508A023C9A0,
    0x45A82827C6ACADBE,0xEEC5872AD61110B4,0xB0C2837C55572820,
    0x45A82827C6ACADBE,0x8B95B1F5DC6262A4,0x1CE49508A023C9A0};
  I64 mask=0;
  CDC *base,*update=DCNew(13,5),*diff;
  I64 i,m,k,n,x,y,t,h,s;
  U8 pixels[256];
  for (i=0;i<sizeof(pixels);i++) pixels[i]=i*17+i/11;
  for (m=0;m<5;m++) {
    switch (m) {
      case 0: base=DCNew(12,5); break;
      case 1: base=DCNew(7,12); break;
      case 2: base=DCNew(22,6); break;
      case 3: base=DCNew(13,5); break;
      case 4: base=DCNew(25,5); break;
    }
    t=h=s=0;
    for (k=0;k<161;k++) {
      n=base->width_internal*base->height;
      MemCpy(base->body,pixels,n);
      MemCpy(update->body,pixels,80);
      if (k>=81)
        base->body[(k-81)%n]^=RED;
      else if (k)
        update->body[k-1]^=RED;
      diff=DCDiff(base,update);
      t=t*31+(diff!=NULL);
      if (diff) {
        s=s*31+diff->width+diff->height*256+diff->x0*65536+diff->y0*16777216;
        for (y=0;y<diff->height;y++)
          for (x=0;x<diff->width;x++)
            h=h*31+GrPeek0(diff,x,y);
        DCDel(diff);
      }
    }
    i=3*m;
    if (t==want[i] && h==want[i+1] && s==want[i+2]) Bts(&mask,m);
    DCDel(base);
  }
  DCDel(update);
  return mask;
}

"Packed bitmaps %X %X DONE\n",BlotPacked,DiffPacked;
