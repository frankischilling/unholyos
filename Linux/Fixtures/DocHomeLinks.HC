// EdLinkCvt preserves the requested file name for edits. DocLinkFile
// returns the file that supplies the bytes after searching parents.
Bool DocHomePath(U8 *link,I64 type,U8 *edit,U8 *source)
{
  U8 *file=NULL,*path=DocLinkFile(link);
  Bool ok=EdLinkCvt(link,&file)==type && file && path &&
          *file==blkdev.boot_drv_let && *path==blkdev.boot_drv_let &&
          !StrCmp(file+1,edit) && !StrCmp(path+1,source);
  if (!ok)
    "Wrong Home link %s %s %s\n",link,file,path;
  Free(file);
  Free(path);
  return ok;
}

U0 DocHomeLinks()
{
  I64 hits=0;
  if (DocHomePath("~/PersonalMenu.DD",LK_FILE,
                  ":/Home/PersonalMenu.DD",":/PersonalMenu.DD.Z")) hits++;
  if (DocHomePath("FI:~/PersonalMenu.DD.Z",LK_FILE,
                  ":/Home/PersonalMenu.DD.Z",":/PersonalMenu.DD.Z")) hits++;
  if (DocHomePath("~/PersonalNotes.DD",LK_FILE,
                  ":/Home/PersonalNotes.DD",":/PersonalNotes.DD.Z")) hits++;
  if (DocHomePath("PI:~/PersonalNotes.DD.Z",LK_PLAIN,
                  ":/Home/PersonalNotes.DD.Z",":/PersonalNotes.DD.Z")) hits++;
  if (DocHomePath("FL:~/PersonalNotes.DD,2",LK_FILE_LINE,
                  ":/Home/PersonalNotes.DD",":/PersonalNotes.DD.Z")) hits++;
  if (DocHomePath("::/PersonalMenu.DD",LK_FILE,
                  ":/PersonalMenu.DD.Z",":/PersonalMenu.DD.Z")) hits++;
  if (Ed("FF:~/PersonalMenu.DD,Copy this file",EDF_BAIL)) hits++;
  if (Ed("PF:~/PersonalNotes.DD.Z,Place your notes",EDF_BAIL)) hits++;
  "Home link paths %d DONE\n",hits;
}

DocHomeLinks;
