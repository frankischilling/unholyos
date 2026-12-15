// Run this file to save one top-down 24-bit BMP.
U0 WebCamSnap(U8 *path)
{
  I64 i,n=0;
  U8 *b;
  if (FileFind(path)) {
    "%s already exists.\n",path;
    return;
  }
  b=CAlloc(230454);
  if (!b) return;
  if (WebCamStart) {
    for (i=0;i<400 && !n;i++) {
      Sleep(10);
      n=WebCamRead(b+54,230400);
    }
    WebCamStop;
    if (n>0) {
      b[0]='B'; b[1]='M';
      b[2]=0x36; b[3]=0x84; b[4]=3;
      b[10]=54; b[14]=40;
      b[18]=64; b[19]=1;
      b[22]=16; b[23]=255; b[24]=255; b[25]=255;
      b[26]=1; b[28]=24;
      b[35]=0x84; b[36]=3;
      if (FileWrite(path,b,230454))
        "Saved %s\n",path;
      else
        "Write failed.\n";
    } else
      "No complete frame.\n";
  }
  Free(b);
}
WebCamSnap("~/Sight.BMP");
