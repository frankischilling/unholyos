// Include this file to define helpers. No devices open on include.
#ifndef MAC_FRAME_BYTES
#define MAC_FRAME_BYTES 230400
#define MAC_FRAME_WIDTH 320
#define MAC_FRAME_HEIGHT 240

U8 MacDrive(I64 kind,U8 first='A')
{
  I64 i;
  if (first<'A' || first>'Z' || kind<=0) return 0;
  for (i=first;i<='Z';i++)
    if (MacInfo('Drive',i)==kind)
      return i;
  return 0;
}

Bool MacUSBWritable(U8 letter)
{
  if (MacInfo('Drive',letter)!='USB') return FALSE;
  return DrvIsWritable(letter,FALSE)!=NULL;
}

// Wait in short steps. Always give WinMgr time to publish another frame.
I64 WebCamWait(U8 *buf,I64 capacity,I64 after=0,I64 tries=400)
{
  I64 n;
  while (tries>0) {
    n=WebCamRead(buf,capacity,after);
    if (n) return n;
    tries--;
    if (tries) Sleep(10);
  }
  return 0;
}

I64 WebCamRGB(U8 *buf,I64 x,I64 y)
{
  I64 i;
  if (!buf || x<0 || y<0 || x>=MAC_FRAME_WIDTH || y>=MAC_FRAME_HEIGHT)
    return -1;
  i=3*(y*MAC_FRAME_WIDTH+x);
  return buf[i]+256*buf[i+1]+65536*buf[i+2];
}

I64 WebCamLuma(U8 *buf,I64 x,I64 y)
{
  I64 c=WebCamRGB(buf,x,y);
  if (c<0) return -1;
  return (29*(c&255)+150*((c>>8)&255)+77*(c>>16))/256;
}

// Store camera rows bottom-up for BMP viewers.
Bool WebCamSave(U8 *path,U8 *buf,I64 capacity)
{
  U8 *b;
  I64 cluster,y,row_bytes=3*MAC_FRAME_WIDTH;
  if (!path || !buf || capacity<MAC_FRAME_BYTES || FileFind(path))
    return FALSE;
  b=CAlloc(54+MAC_FRAME_BYTES);
  if (!b) return FALSE;
  b[0]='B'; b[1]='M';
  b[2]=0x36; b[3]=0x84; b[4]=3;
  b[10]=54; b[14]=40;
  b[18]=64; b[19]=1;
  b[22]=MAC_FRAME_HEIGHT;
  b[26]=1; b[28]=24;
  b[35]=0x84; b[36]=3;
  for (y=0;y<MAC_FRAME_HEIGHT;y++)
    MemCpy(b+54+y*row_bytes,buf+(MAC_FRAME_HEIGHT-1-y)*row_bytes,row_bytes);
  cluster=FileWrite(path,b,54+MAC_FRAME_BYTES);
  Free(b);
  return cluster!=0;
}
#endif
