#include "~/Snippets/Mac.HC"
U0 WebCamSnap(U8 *path)
{
  I64 n;
  U8 *buf;
  if (FileFind(path)) {
    "%s already exists.\n",path;
    return;
  }
  buf=MAlloc(MAC_FRAME_BYTES);
  if (!buf) return;
  if (WebCamStart) {
    n=WebCamWait(buf,MAC_FRAME_BYTES);
    WebCamStop;
    if (n<=0)
      "No complete frame.\n";
    else if (WebCamSave(path,buf,MAC_FRAME_BYTES))
      "Saved %s\n",path;
    else
      "Write failed.\n";
  }
  Free(buf);
}
WebCamSnap("~/Sight.BMP");
