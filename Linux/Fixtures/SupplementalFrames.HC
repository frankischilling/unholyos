// Bind the same test to Sup1Utils/FileBMP.HC in a private symbol table.
I64 supplemental_frames;

U0 SupplementalFrameTask(U8 *file)
{
  U8 *probe="::/FrameDates.HC";
  if (!FileFind(probe)) probe="B:/FrameDates.HC";
  try {
    if (ExeFile(file,CCF_JUST_LOAD) && ExeFile(probe,CCF_JUST_LOAD))
      supplemental_frames=ExePrint("FrameDates(TRUE);");
  } catch {
    supplemental_frames=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
}

U0 SupplementalFrames()
{
  CTask *task;
  U8 *file="::/Home/Supplemental/Sup1Utils/FileBMP.HC.Z";
  if (!FileFind(file)) file="B:/FileBMP.HC.Z";
  supplemental_frames=0;
  task=Spawn(&SupplementalFrameTask,file,"Movie dates",,Fs);
  if (task) DeathWait(&task);
  "Supplemental frames %X DONE\n",supplemental_frames;
}

SupplementalFrames;
