// Triangle sweeps and mesh callbacks from Terry A. Davis's GrPrimatives.HC
// and GrComposites.HC.
I64 fc_data[34][32][8],fc_times[6],fc_seed,fc_order,fc_calls,fc_transforms;
CMeshTri *fc_edit;
CTask *fc_window;

I64 FCNext()
{
  fc_seed=fc_seed*6364136223846793005+1442695040888963407;
  return (fc_seed>>48)%24;
}

U0 FCTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  fc_transforms++;
  fc_order=fc_order*31+*x*11+*y*7+*z;
  *x+=dc->x;
  *y+=dc->y;
  *z+=dc->z;
}

U0 FCLight(CDC *dc,CD3I32 *p,CD3I32 *q,CD3I32 *r,CColorROPU32 color)
{
  fc_order=fc_order*31+p->x*17+q->x*11+r->y*7+color;
  dc->color=color;
  if (fc_edit && fc_calls<4) fc_edit[fc_calls].nums[1]=5;
  fc_calls++;
}

U0 FCReset(CDC *dc,I64 i)
{
  dc->flags=0;
  DCRst(dc);
  DCFill(dc,WHITE);
  DCDepthBufRst(dc);
  dc->cur_x=i%17;
  dc->cur_y=i%13;
  dc->nearest_dist=I64_MAX;
  dc->color=GREEN;
  dc->dither_probability_u16=3001*i;
  dc->x=2; dc->y=3; dc->z=5;
  fc_calls=fc_order=fc_transforms=0;
  fc_edit=NULL;
  Seed(1234567+i);
}

U0 FCRecord(I64 *a,CDC *dc,I64 count)
{
  I64 i,n=dc->width_internal*dc->height,h=0,d=0;
  a[0]=count;
  for (i=0;i<n;i++) {
    h=h*31+dc->body[i];
    if (dc->depth_buf) d=d*31+dc->depth_buf[i];
  }
  a[1]=h; a[2]=d;
  a[3]=Fs->rand_seed;
  a[4]=dc->color;
  a[5]=dc->collision_cnt;
  a[6]=dc->nearest_dist;
  a[7]=dc->dither_probability_u16;
  if (dc->flags&DCF_RECORD_EXTENTS) {
    a[4]=dc->min_x; a[5]=dc->max_x;
    a[7]=dc->min_y*65536+dc->max_y;
  }
  if (fc_calls || fc_transforms) {
    a[5]=fc_order; a[6]=fc_calls; a[7]=fc_transforms;
  }
}

U0 FCGeometry(CD3I32 *p,CMeshTri *t)
{
  I64 i;
  for (i=0;i<6;i++) {
    p[i].x=10+FCNext;
    p[i].y=8+FCNext;
    p[i].z=12+FCNext;
  }
  for (i=0;i<4;i++) {
    t[i].nums[0]=0;
    t[i].nums[1]=i+1;
    t[i].nums[2]=i+2;
    t[i].color=3+i;
  }
}

U0 FCEdge(I64 i,CDC *dc,CD3I32 *p,Bool vertical)
{
  I64 j,x;
  FCReset(dc,i);
  p[0].x=1; p[0].y=10; p[0].z=i;
  p[1].x=17; p[1].y=0; p[1].z=I32_MIN+i;
  p[2].x=20; p[2].y=6; p[2].z=i;
  if (i&1) p[2].y=14;
  if (i&2) p[0].z=I32_MIN+i;
  if (i&4) p[2].z=I32_MIN+i;
  if (vertical)
    for (j=0;j<3;j++) {
      x=p[j].x;
      p[j].x=p[j].y;
      p[j].y=x;
    }
  FCRecord(fc_data[16+vertical][i],dc,GrFillTri0(dc,p,p+1,p+2));
}

U0 FCCase(I64 i,CDC *dc,CDC *flat,CD3I32 *p,CMeshTri *t)
{
  I64 j,n;
  FCGeometry(p,t);
  FCReset(flat,i);
  flat->color=ROP_XOR+BLUE;
  FCRecord(fc_data[0][i],flat,GrFillTri0(flat,p,p+1,p+2));
  FCReset(flat,i);
  flat->color=ROPF_PROBABILITY_DITHER+(RED<<16)+GREEN;
  FCRecord(fc_data[1][i],flat,GrRectB(flat,p[0].x,p[0].y,p[1].x,p[1].y));
  for (j=2;j<=8;j++) {
    FCReset(dc,i);
    switch (j) {
      case 2: dc->color=ROP_XOR+BLUE; break;
      case 3: dc->color=ROPF_DITHER+(WHITE<<16)+RED; break;
      case 4: dc->color=ROPF_PROBABILITY_DITHER+(CYAN<<16)+RED; break;
      case 5:
        dc->color=ROP_COLLISION;
        dc->bkcolor=BLUE;
        break;
      case 6:
        DCExtentsInit(dc);
        dc->flags|=DCF_DONT_DRAW|DCF_LOCATE_NEAREST;
        break;
      case 7:
      case 8:
        dc->win_task=fc_window;
        dc->flags|=DCF_SCRN_BITMAP;
        if (j==7) dc->flags|=DCF_ON_TOP;
        dc->color=ROPF_PROBABILITY_DITHER+(YELLOW<<16)+GREEN;
        break;
    }
    n=GrFillTri0(dc,p,p+1,p+2);
    FCRecord(fc_data[j][i],dc,n);
  }
  dc->win_task=Fs;
  for (j=9;j<=15;j++) {
    FCReset(dc,i);
    DCSymmetrySet(dc,10,0,10,1);
    if (i&1) dc->flags|=DCF_SYMMETRY;
    if (i&2) dc->flags|=DCF_JUST_MIRROR;
    if (i&4) dc->flags|=DCF_TRANSFORMATION;
    if (j==10 || j==13 || j==15) dc->transform=&FCTransform;
    if (j==13 || j==14 || j==15) dc->lighting=&FCLight;
    if (j==15) fc_edit=t;
    switch (j) {
      case 9:
      case 10: n=GrFillPoly3(dc,1+i%6,p); break;
      case 11: n=GrRect3(dc,i-8,12-i%8,5,12-i%17,i%21-9); break;
      case 12:
      case 13:
      case 14:
      case 15: n=Gr3Mesh(dc,6,p,4,t); break;
    }
    FCRecord(fc_data[j][i],dc,n);
  }
  FCEdge(i,dc,p,FALSE);
  FCEdge(i,dc,p,TRUE);
  for (j=18;j<=25;j++) {
    if (j==24) dc=flat;
    FCReset(dc,i);
    dc->thick=i%7+1;
    dc->color=ROPF_DITHER+(BLACK<<16)+YELLOW;
    switch (j) {
      case 18: n=GrFillCircle(dc,i-9,10,i%12-3,i); break;
      case 19:
        DCExtentsInit(dc);
        n=GrFillCircle(dc,12-i,24-i,i,GR_PEN_BRUSHES_NUM+i);
        break;
      case 20: n=GrLine3(dc,-3,i-8,6,19,11,i); break;
      case 21:
        dc->color=ROPF_PROBABILITY_DITHER+(RED<<16)+CYAN;
        n=GrLine3(dc,12,-3,i,5,21,7,1,i);
        break;
      case 22:
        dc->transform=&FCTransform;
        DCSymmetrySet(dc,9,0,9,1);
        dc->flags|=DCF_SYMMETRY|DCF_TRANSFORMATION;
        if (i&1) dc->flags|=DCF_JUST_MIRROR;
        n=GrLine3(dc,3,2,5,12,9,13,1+i%4,i%5);
        break;
      case 23:
        dc->flags|=DCF_TRANSFORMATION;
        GrBorder(dc,-4,2,17,14,i%3+1,i%5);
        n=dc->db_z;
        break;
      case 24: n=GrLine3(dc,22,8,i,-2,8,-1); break;
      case 25: n=GrLine3(dc,10,21,i,10,-3,4); break;
    }
    FCRecord(fc_data[j][i],dc,n);
  }
}

U0 FCBlot(CDC *dc)
{
  CDC *img=DCNew(9,7);
  I64 *a,i,j,k,n,x,y,z,flags;
  U16 saved[9];
  U8 *sprite;
  for (k=0;k<img->width_internal*img->height;k++)
    if (k%7) img->body[k]=k%16;
    else img->body[k]=TRANSPARENT;
  sprite=DC2Sprite(img);
  dc->win_task=fc_window;
  for (i=0;i<32;i++)
    for (j=26;j<=33;j++) {
      FCReset(dc,i);
      dc->brush=img;
      dc->db_z=765;
      dc->flags|=DCF_SCRN_BITMAP|DCF_TRANSFORMATION;
      if (i&1) dc->color=ROP_MONO|RED|ROPF_DITHER|(BLUE<<16);
      if (i&2) dc->flags|=DCF_ON_TOP;
      if (i&4) dc->r[8]=GR_SCALE;
      if (i&8) dc->r[9]=-GR_SCALE;
      if (j!=26) dc->r[0]=dc->r[5]=2*GR_SCALE;
      if (j==28 || j==30) dc->r[4]=GR_SCALE/2;
      if (j==31) dc->transform=&FCTransform;
      for (k=0;k<dc->width_internal*dc->height;k++)
        dc->depth_buf[k]=k%13;
      x=i%11-4; y=i%9-6; z=i%16-7;
      if (i&16) x+=9;
      if (j==33) {
        dc->flags&=~DCF_SCRN_BITMAP;
        for (k=0;k<dc->width_internal*dc->height;k++)
          dc->body[k]=k%16;
        n=GrBlot3(dc,x,y,z,dc);
      } else if (j==32) {
        fc_window->next_task=NULL;
        fc_window->win_z_num=1;
        flags=GetRFlags;
        CLI
        for (k=0;k<9;k++) {
          saved[k]=gr.win_z_buf[k/3*TEXT_COLS+k%3];
          gr.win_z_buf[k/3*TEXT_COLS+k%3]=1+(k&1);
        }
        n=GrBlot3(dc,x,y,z,img);
        for (k=0;k<9;k++)
          gr.win_z_buf[k/3*TEXT_COLS+k%3]=saved[k];
        SetRFlags(flags);
        fc_window->next_task=sys_winmgr_task;
      } else if (j>=29) {
        Sprite3(dc,x,y,z,sprite);
        n=0;
      } else n=GrBlot3(dc,x,y,z,img);
      a=fc_data[j][i];
      FCRecord(a,dc,n);
      a[5]=dc->db_z; a[6]=dc->brush==img;
      dc->brush=NULL;
    }
  dc->win_task=Fs;
  Free(sprite);
  DCDel(img);
}

U0 FCRun()
{
  CDC *dc=DCNew(23,19),*flat=DCNew(23,19);
  CD3I32 p[6];
  CMeshTri t[4];
  I64 i,j;
  F64 start;
  fc_window=CAlloc(sizeof(CTask));
  fc_window->pix_left=3; fc_window->pix_top=2;
  fc_window->pix_right=19; fc_window->pix_bottom=16;
  fc_window->scroll_x=-3; fc_window->scroll_y=4;
  fc_window->scroll_z=-1;
  fc_window->next_task=sys_winmgr_task;
  fc_seed=8675309;
  DCDepthBufAlloc(dc);
  for (i=0;i<32;i++) FCCase(i,dc,flat,p,t);
  FCBlot(dc);
  DCDel(flat);
  DCDel(dc);
  Free(fc_window);
  dc=DCNew(640,480);
  DCDepthBufAlloc(dc);
  FCGeometry(p,t);
  for (i=0;i<6;i++) {
    p[i].x=120+i*23; p[i].y=210+(i*37)%67; p[i].z=30+i;
  }
  for (j=0;j<3;j++) {
    FCReset(dc,7);
    dc->color=ROPF_PROBABILITY_DITHER+(CYAN<<16)+RED;
    start=tS;
    for (i=0;i<512;i++) GrFillTri0(dc,p,p+1,p+2);
    fc_times[j]=ToI64((tS-start)*1000000);
    FCReset(dc,11);
    dc->flags|=DCF_TRANSFORMATION;
    start=tS;
    for (i=0;i<128;i++) Gr3Mesh(dc,6,p,4,t);
    fc_times[3+j]=ToI64((tS-start)*1000000);
  }
  DCDel(dc);
  "FCDATA %X %X %X\n",fc_data,fc_times,&Gr3Mesh;
}
