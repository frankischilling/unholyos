I64 GrScrnBlotProbe()
{
  CDC *dc=DCNew(40,1),*img=DCNew(48,1);
  U8 *body=dc->body;
  I64 i,expected,result=0;
  Bool okay=TRUE;

  img->width_internal=40;
  MemSet(dc->body,0x5A,40);
  for (i=0;i<40;i++)
    if (i%3)
      img->body[i]=0x80+i;
    else
      img->body[i]=TRANSPARENT;
  DCBlotColor8(dc,img);
  for (i=0;i<40;i++) {
    expected=0x5A;
    if (i%3)
      expected=0x80+i;
    if (dc->body[i]!=expected)
      okay=FALSE;
  }
  if (okay)
    result|=1;

  okay=TRUE;
  dc->body=img->body+1;
  MemSet(img->body,TRANSPARENT,41);
  img->body[0]=0x2A;
  DCBlotColor8(dc,img);
  for (i=0;i<41;i++)
    if (img->body[i]!=0x2A)
      okay=FALSE;
  if (okay)
    result|=2;

  okay=TRUE;
  dc->body=img->body;
  img->body++;
  for (i=0;i<40;i++)
    img->body[i]=0x80+i;
  DCBlotColor8(dc,img);
  for (i=0;i<40;i++)
    if (dc->body[i]!=0x80+i)
      okay=FALSE;
  if (okay)
    result|=4;

  img->body--;
  dc->body=body;
  DCDel(img);
  DCDel(dc);
  return result;
}

"GrScrn blot %X DONE\n",GrScrnBlotProbe;
