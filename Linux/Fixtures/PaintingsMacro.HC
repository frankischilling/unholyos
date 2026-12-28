// Run Terry A. Davis's two Sup1Blog programs in an isolated RAM directory.
// The input is local. The last output contains the links as plain text.
U0 GalleryNote(U8 *st)
{
  U8 *p=st;
  OutU8(0x3FB,3);
  while (*p) {
    while (!(InU8(0x3FD)&32)) {}
    OutU8(0x3F8,*p++);
  }
  Free(st);
}

I64 GalleryFile(U8 *name,I64 stage)
{
  I64 i,j,n,len,off=0;
  U8 *data=FileRead(name,&n),row[STR_LEN],*cursor;
  if (!data) return -1;
  for (i=1;i<=1000;i++) {
    j=1001-i;
    switch (stage) {
      case 1:
        if (j==1) cursor="\x05"; else cursor="";
        StrPrint(row,"<a href=\"Open&amp\n#;A=P%05d!123456Sky %04d "
                     "(Top Painting %d/1000)\n\"%s>Title</a>\n",
                 j,j,j,cursor);
        break;
      case 2:
        StrPrint(row,"#%04d Sky %04d\nP%05d\n",i,i,i);
        break;
      case 3:
        StrPrint(row,"#%03d Sky %04d\nhttp://en.most-famous-paintings.com/"
                     "MostFamousPaintings.nsf/A?Open&amp;A=P%05d\n",i,i,i);
        break;
    }
    len=StrLen(row);
    if (off+len>n || MemCmp(data+off,row,len)) {
      Free(data);
      return -i;
    }
    off+=len;
  }
  Free(data);
  if (off!=n) return -1001;
  return n;
}

Bool GalleryInput()
{
  CJob *head=&Fs->srv_ctrl.next_waiting,*job;
  I64 keys=0,scans=0,ch,sc,i,flags=GetRFlags;
  U64 sum=1;
  U8 *cmd="Ed(\"~/Paintings1.DD.Z\");\n";
  // Inspect the queue without consuming the keys intended for Ed.
  CLI
  for (job=head->next;job!=head;job=job->next)
    if (job->job_code==JOBT_MSG && job->msg_code==MSG_KEY_DOWN) {
      sum=sum*131+job->aux1;
      sum=sum*131+job->aux2;
      if (job->aux2) scans++;
      keys++;
    }
  SetRFlags(flags);
  GalleryNote(MStrPrint("Gallery keys %d %d %X\n",keys,scans,sum));
  if (keys!=23027 || scans!=2001 || sum!=0xBDC148E9AEE06966)
    return FALSE;
  for (i=0;cmd[i];i++)
    if (ScanMsg(&ch,&sc,1<<MSG_KEY_DOWN)!=MSG_KEY_DOWN || sc || ch!=cmd[i])
      return FALSE;
  return TRUE;
}

Bool GalleryRun(U8 *part1,U8 *part2)
{
  I64 i,n,res,left;
  U8 *src,*dst;
  Bool okay;
  ExeFile2(part1,CCF_JUST_LOAD);
  dst=src=CAlloc(128*1000);
  for (i=1000;i>0;i--) {
    StrPrint(dst,"<a href=\"Open&amp;A=P%05d!123456Sky %04d "
                 "(Top Painting %d/1000)\">Title</a>\n",i,i,i);
    dst+=StrLen(dst);
  }
  n=FileWrite("Gallery.html",src,dst-src);
  Free(src);
  if (!n) return FALSE;
  FlushMsgs;
  ExePrint("Main(\"B:/Gallery/Gallery.html\");");
  TaskWait;
  if (!GalleryInput) return FALSE;
  okay=Ed("~/Paintings1.DD.Z");
  left=FlushMsgs;
  n=GalleryFile("Paintings1.DD.Z",1);
  GalleryNote(MStrPrint("Gallery edit %d %d %d\n",okay,left,n));
  if (!okay || left || n<0) return FALSE;
  res=ExeFile2(part2);
  GalleryNote(MStrPrint("Gallery sort %d %d %d\n",res,
                        GalleryFile("Paintings2.DD.Z",2),
                        GalleryFile("Paintings3.DD.Z",3)));
  return res==2000;
}

U0 Gallery()
{
  U8 *home,*dir;
  Bool okay=FALSE;
  while (!Bt(&sys_run_level,RLf_ADAM_SERVER)) Yield;
  WinMax;
  AutoComplete(0);
  GalleryNote(StrNew("Gallery start\n"));
  if (Let2Drv('B')->bd->type!=BDT_RAM || !DirMk("B:/Gallery")) return;
  home=StrNew(blkdev.home_dir);
  dir=DirCur;
  HomeSet("B:/Gallery");
  Cd("B:/Gallery");
  try {
    if (FileFind("B:/Paintings1.HC"))
      okay=GalleryRun("B:/Paintings1.HC","B:/Paintings2.HC");
    else
      okay=GalleryRun("::/Home/Supplemental/Sup1Blog/Paintings1.HC.Z",
                      "::/Home/Supplemental/Sup1Blog/Paintings2.HC.Z");
  } catch {
    Fs->catch_except=TRUE;
  }
  FlushMsgs;
  Cd(dir);
  HomeSet(home);
  Free(dir);
  Free(home);
  GalleryNote(MStrPrint("Gallery done %d\n",okay));
}

Gallery;
