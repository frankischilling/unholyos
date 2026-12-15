// Measure brightness near the center of the frame. Save nothing.
U0 WebCamMeter()
{
  I64 i,j,n,last=0,sum;
  U8 *buf=MAlloc(230400);
  if (!buf) return;
  if (WebCamStart) {
    "Center brightness (0-255). Press any key to stop.\n";
    while (!ScanKey) {
      n=WebCamRead(buf,230400,last);
      if (n<0) break;
      if (n>0) {
        sum=0;
        for (i=112;i<128;i++)
          for (j=3*(i*320+152);j<3*(i*320+168);j+=3)
            sum+=buf[j]*29+buf[j+1]*150+buf[j+2]*77;
        "Frame %d  brightness %d\n",n,sum/65536;
        last=n;
      }
      Sleep(250);
    }
    WebCamStop;
  }
  Free(buf);
}
WebCamMeter;
