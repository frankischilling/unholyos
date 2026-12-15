// Compare the middle of the picture to a grid across the whole frame.
#include "~/Snippets/Mac.HC"
U0 WebCamMeter()
{
  I64 i,j,n,last=0,sum,scene;
  U8 *buf=MAlloc(230400);
  if (!buf) return;
  if (WebCamStart) {
    "Scene and center brightness (0-255). Press any key to stop.\n";
    while (!ScanKey) {
      n=WebCamRead(buf,230400,last);
      if (n<0) break;
      if (n>0) {
        sum=0;
        for (i=112;i<128;i++)
          for (j=3*(i*320+152);j<3*(i*320+168);j+=3)
            sum+=buf[j]*29+buf[j+1]*150+buf[j+2]*77;
        scene=0;
        for (i=8;i<240;i+=16)
          for (j=8;j<320;j+=16)
            scene+=WebCamLuma(buf,j,i);
        "Frame %d scene %d center %d\n",n,scene/300,sum/65536;
        last=n;
      }
      Sleep(250);
    }
    WebCamStop;
  }
  Free(buf);
}
WebCamMeter;
