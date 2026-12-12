// Use GR2BMPLst from Terry A. Davis's supplemental Sup1Utils/FileBMP.HC.
U8 *bitmap_frames[4];
I64 bitmap_sizes[4],bitmap_movie[6];

U0 BitmapMovie()
{
  CDC *base=DCNew(640,480),*update,*patch;
  I64 i,x,y;
  U8 *st;
  DirMk("B:/PATCH");
  for (y=0;y<480;y++)
    for (x=0;x<640;x++)
      base->body[y*640+x]=(x+y*3)&15;
  GRWrite("B:/PATCH/1000.GR.Z",base);
  update=DCCopy(base);
  for (y=4;y<=12;y++)
    for (x=9;x<=29;x++)
      if ((x+y)%5) update->body[y*640+x]^=7;
      else update->body[y*640+x]=TRANSPARENT;
  patch=DCDiff(base,update);
  if (patch) {
    bitmap_movie[0]=patch->x0; bitmap_movie[1]=patch->y0;
    bitmap_movie[2]=patch->width; bitmap_movie[3]=patch->height;
    GRWrite("B:/PATCH/2400.GR.Z",patch);
    DCDel(patch);
  }
  DCDel(update);
  DCDel(base);
  patch=DCNew(13,7);
  for (i=0;i<patch->height*patch->width_internal;i++)
    if (i%4) patch->body[i]=i%15;
    else patch->body[i]=TRANSPARENT;
  patch->x0=-3; patch->y0=477;
  GRWrite("B:/PATCH/3800.GR.Z",patch);
  patch->x0=631; patch->y0=-2;
  GRWrite("B:/PATCH/4C00.GR.Z",patch,0);
  DCDel(patch);
  bitmap_movie[4]=GR2BMPLst("B:/PATCH/*.GR.Z",,"B:/PATCH/F%d.BMP.Z",10.0);
  if (bitmap_movie[4]==4)
    for (i=0;i<4;i++) {
      st=MStrPrint("B:/PATCH/F%d.BMP.Z",i);
      bitmap_frames[i]=FileRead(st,&bitmap_sizes[i]);
      Free(st);
    }
  bitmap_movie[5]=FileFind("B:/PATCH/2400.GR.Z")!=NULL;
  "PATCHDATA %X %X %X\n",bitmap_movie,bitmap_frames,bitmap_sizes;
}
