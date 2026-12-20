// Open in a separate terminal so the calling terminal stays available.
#include "~/Snippets/Mac.HC"
U0 PhotoBooth()
{
  I64 ch,n,last=0;
  Bool save=FALSE;
  U8 *path="~/Booth.BMP",*buf=MAlloc(MAC_FRAME_BYTES);
  if (!buf) return;
  if (WebCamStart(TRUE)) {
    while (TRUE) {
      n=WebCamRead(buf,MAC_FRAME_BYTES,last);
      if (n<0) break;
      if (n>0) last=n;
      if (ScanKey(&ch)) {
        save=ch==CH_SPACE && last>0;
        break;
      }
      Sleep(10);
    }
    WebCamStop;
    if (save) {
      if (WebCamSave(path,buf,MAC_FRAME_BYTES)) {
        "Saved %s\n",path;
        DocPhoto(,path);
      } else
        "Save failed. Check for an existing Booth.BMP.\n";
    } else
      "No picture saved.\n";
  }
  Free(buf);
}
PhotoBooth;
