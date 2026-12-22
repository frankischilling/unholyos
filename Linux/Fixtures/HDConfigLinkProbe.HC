// Save an empty graph with Terry A. Davis's original Sup1HDAudio/HDCfg.HC.
// Keep the generated file on the test RAM disk.
U0 HDConfigLinkProbe()
{
  CDoc *doc;
  CDocEntry *e;
  U8 *old_home=blkdev.home_dir,*link,*file,*src;
  I64 bits=0,inhibit=Fs->win_inhibit;
  Fs->win_inhibit|=WIF_SELF_ODE;
  Init;
  blkdev.home_dir="B:/";
  HDCfgSave;
  blkdev.home_dir=old_home;
  CleanUp;
  Fs->win_inhibit=inhibit;
  doc=DocRead("B:/HDAudioCfg.HC.Z",DOCF_NO_CURSOR);
  for (e=doc->head.next;e!=doc;e=e->next)
    if (link=DocEntryLink(doc,e)) {
      if (!StrCmp(link,"::/TempleOS/Adam/Snd/HDCfg.HC.Z")) bits|=1;
      if (!StrCmp(e->tag,"::/TempleOS/Adam/Snd/HDCfg.HC.Z")) bits|=2;
      file=DocLinkFile(link);
      if (file && !StrCmp(file+1,":/Home/Supplemental/Sup1HDAudio/HDCfg.HC.Z") &&
          *file==blkdev.boot_drv_let) {
        bits|=4;
        src=FileRead(file);
        if (src && StrFind("U0 HDCfgSave()",src) && DocLinkChk(doc,link))
          bits|=8;
        Free(src);
      }
      Free(file);
      Free(link);
      break;
    }
  DocDel(doc);
  "HD config link %X DONE\n",bits;
}

HDConfigLinkProbe;
