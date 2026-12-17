// Tests.HC
// Exercises FileManager operations in a scratch directory.

// Run after loading FileManager.HC. Uses only a new B:/UfmTest folder.
I64 UfmTestFailures;

U0 UfmExpect(Bool ok,U8 *what)
{
  if (ok) "PASS  %s\n",what;
  else {
    "FAIL  %s\n",what;
    UfmTestFailures++;
  }
}

I64 FileManagerTest()
{
  UFilePane p,other;
  U8 *buf,*msg,*old,*now;
  CDirEntry *e;
  I64 i;
  CDoc *d;
  UfmDesk *ui;

  UfmTestFailures=0;
  if (!Let2Drv('B',FALSE) || !DrvIsWritable('B',FALSE) ||
      FileFind("B:/UfmTest") || !DirMk("B:/UfmTest")) {
    "Need a writable B drive with no UfmTest entry.\n";
    return -1;
  }
  old=DirCur;
  MemSet(&p,0,sizeof(UFilePane));
  MemSet(&other,0,sizeof(UFilePane));
  UfmExpect(UfmLeaf("note.DD") && !UfmLeaf("..") && !UfmLeaf("a/b") &&
    !UfmLeaf("*") && !UfmLeaf("f;g") && !UfmLeaf("a?"),"Literal names");
  UfmExpect(UfmInside("B:/foo","B:/FOO/bar") &&
    !UfmInside("B:/foo","B:/foobar"),"Folder boundaries");
  DirMk("B:/UfmTest/From");
  DirMk("B:/UfmTest/From/Empty");
  buf=MAlloc(65539);
  for (i=0;i<65539;i++) buf[i]=i*17;
  FileWrite("B:/UfmTest/From/Data.BIN",buf,65539);
  Free(buf);
  FileWrite("B:/UfmTest/From/Zero.TXT","",0);
  FileWrite("B:/UfmTest/From/Note.DD","blue",4);
  FileWrite("B:/UfmTest/Peer.DD","gold",4);
  UfmExpect(UfmGo(&p,"B:/UfmTest") && p.count==2,"Browse");
  e=UfmCurrent(&p);
  if (e) {
    UfmMark(&p,e,TRUE);
    UfmMark(&p,e,TRUE);
    UfmExpect(p.marked==1,"Mark once");
    UfmExpect(!UfmTransfer(e,"B:/UfmTest/From/Loop",FALSE) &&
      !FileFind("B:/UfmTest/From/Loop"),"Reject self nesting");
    UfmExpect(UfmTransfer(e,"B:/UfmTest/To",FALSE),"Copy tree");
  }
  UfmExpect(IsDir("B:/UfmTest/To/Empty") &&
    FileFind("B:/UfmTest/To/Zero.TXT"),"Empty folder and file");
  UfmExpect(UfmEqual("B:/UfmTest/From/Data.BIN","B:/UfmTest/To/Data.BIN"),
    "Multi-block copy plus tail");
  UfmExpect(!UfmEqual("B:/UfmTest/From/Note.DD","B:/UfmTest/Peer.DD"),
    "Same length, different bytes");
  UfmExpect(UfmGo(&p,"B:/UfmTest/From") && p.count==4,"Enter folder");
  p.sort=1;
  UfmSort(&p);
  if (p.count==4) UfmExpect(p.rows[1]->size==65539,"Size order");
  e=FilesFind("B:/UfmTest/From/Note.DD",FUF_SINGLE);
  if (e) {
    UfmExpect(!UfmTransfer(e,"B:/UfmTest/Peer.DD",TRUE) &&
      FileFind(e->full_name) && !UfmEqual(e->full_name,"B:/UfmTest/Peer.DD"),
      "No clobber on move");
    msg=UfmZip(e);
    Free(msg);
    UfmExpect(FileFind("B:/UfmTest/From/Note.DD.Z"),"Compress");
    DirTreeDel(e);
  }
  e=FilesFind("B:/UfmTest/To",FUF_SINGLE);
  if (e) {
    UfmExpect(UfmTransfer(e,"B:/UfmTest/Renamed",TRUE) &&
      !IsDir("B:/UfmTest/To") && IsDir("B:/UfmTest/Renamed"),"Move tree");
    DirTreeDel(e);
  }
  UfmGo(&p,"B:/UfmTest");
  p.deep=TRUE;
  Free(p.mask);
  p.mask=StrNew("*.DD");
  UfmLoad(&p);
  UfmExpect(p.count==3,"Recursive file mask");
  ui=CAlloc(sizeof(UfmDesk));
  UfmExpect(UfmGo(&other,"B:/UfmTest/From"),"Independent second pane");
  d=UfmPage(&p,&other,&p,"Testing",ui,624,456);
  UfmExpect(d!=NULL && ui->count<128,"DolDoc frame");
  UfmExpect(UfmAt(ui,40,139)==1000 && UfmAt(ui,355,139)==1100 &&
    UfmAt(ui,12,139)==1400 && UfmAt(ui,321,139)==1500,"Rows and marks");
  UfmExpect(UfmAt(ui,289,56)==18 && UfmAt(ui,264,440)==18 &&
    UfmKey(ui,0,SC_F5)==18,"Copy shortcuts");
  UfmExpect(UfmKey(ui,0,SC_F8)==20 && UfmKey(ui,0,SC_F10)==9 &&
    UfmKey(ui,CH_ESC,0)==9,"Delete and exit shortcuts");
  DocDel(d);
  UfmSelect(&p,203,ui->rows);
  UfmSelect(&p,201,ui->rows);
  UfmExpect(p.pos==1 && p.marked==1,"Row keyboard navigation");
  UfmSelect(&p,205,ui->rows);
  UfmSelect(&p,203,ui->rows);
  UfmExpect(p.pos==2 && UfmSelect(&p,1200,ui->rows)==10 && p.pos==0,"Open and clamp");
  UfmExpect(UfmSelect(&p,1600,ui->rows)==18 && p.marked==2,"Cross-pane drop");
  ui->dark=TRUE;
  ui->menu=70;
  d=UfmPage(&p,&other,&p,"Testing",ui,624,456);
  UfmExpect(d && ui->options>0 && UfmKey(ui,'\n',0)==10 &&
    UfmAt(ui,40,139)==0,"Menu shields the pane");
  UfmKey(ui,CH_ESC,0);
  UfmExpect(!ui->menu,"Esc closes the menu");
  DocDel(d);
  ui->drag=1000;
  d=UfmPage(&p,&other,&p,"Testing",ui,496,336);
  UfmExpect(d && !ui->drag && !ui->single && ui->rows==9 &&
    UfmAt(ui,40,120)==1000 && UfmAt(ui,282,120)==1100,"Resize both panes");
  ui->drag=1000;
  UfmExpect(UfmDrop(ui,260,120) && !UfmDrop(ui,249,120) &&
    !UfmDrop(ui,260,300),"Resized drag bounds");
  DocDel(d);
  d=UfmPage(&p,&other,&p,"Ready.",ui,240,184);
  UfmExpect(d && ui->single && ui->rows==6 && UfmAt(ui,40,46)==1000 &&
    UfmAt(ui,182,26)==101 && UfmAt(ui,12,26)==130,"Six rows and both tabs");
  ui->drag=1000;
  UfmExpect(UfmDrop(ui,160,26) && !UfmDrop(ui,60,26) &&
    !UfmDrop(ui,160,50),"Drop only on opposite tab");
  ui->drag=0;
  UfmExpect(UfmAt(ui,60,174)==18 && UfmAt(ui,16,154)==140 &&
    UfmAt(ui,220,174)==39,"Compact actions");
  DocDel(d);
  d=UfmPage(&p,&other,&p,"A message longer than this window can display",ui,240,184);
  UfmExpect(d && UfmAt(ui,60,174)==18 && UfmAt(ui,10,154)==78 &&
    UfmAt(ui,230,154)==77,"Status preserves action buttons");
  DocDel(d);
  d=UfmPage(&p,&other,&other,"Ready.",ui,240,184);
  UfmExpect(d && UfmAt(ui,40,46)==1100 && UfmAt(ui,12,46)==1500 &&
    UfmAt(ui,70,26)==100 && UfmAt(ui,126,26)==131,"Switch narrow pane");
  DocDel(d);
  d=UfmPage(&p,&other,&p,"Ready.",ui,160,96);
  UfmExpect(d && ui->rows==2 && !ui->tiny && UfmAt(ui,148,86)==120,
    "Smallest window");
  UfmSelect(&p,207,ui->rows);
  UfmExpect(p.pos==2 && p.marked==2 && UfmSelect(&p,1200,ui->rows)==10 &&
    p.pos==2,"Resized page selection");
  DocDel(d);
  ui->menu=72;
  ui->choice=0;
  d=UfmPage(&p,&other,&p,"Testing",ui,160,96);
  UfmExpect(d && ui->options==11 && ui->visible==3 &&
    UfmAt(ui,110,75)==76 && UfmKey(ui,'\n',0)==21,"Short menu fits");
  UfmKey(ui,0,SC_CURSOR_UP);
  DocDel(d);
  d=UfmPage(&p,&other,&p,"Testing",ui,160,96);
  UfmExpect(d && ui->first==9 && ui->visible==2 &&
    UfmAt(ui,70,46)==39 && UfmKey(ui,'\n',0)==39,"Menu wrap and last action");
  DocDel(d);
  buf=UfmClip("AnotherDocument.HC",13,TRUE);
  UfmExpect(!StrCmp(buf,"Anoth...nt.HC"),"Keep filename and extension");
  Free(buf);
  d=UfmPage(&p,&other,&p,"Ready.",ui,456,144);
  UfmExpect(d && !ui->single && ui->compact && UfmAt(ui,302,46)==1100 &&
    UfmAt(ui,10,24)==130,"Short two-pane layout");
  DocDel(d);
  d=UfmPage(&p,&other,&p,"Ready.",ui,304,456);
  UfmExpect(d && ui->single && ui->details && UfmAt(ui,50,400)==13 &&
    UfmAt(ui,210,25)==101,"Tall narrow layout");
  DocDel(d);
  d=UfmPage(&p,&other,&p,"Testing",ui,160,80);
  UfmExpect(d && ui->tiny && !ui->menu && UfmKey(ui,0,SC_F8)==0 &&
    UfmKey(ui,0,SC_F11)==39 && UfmAt(ui,10,10)==39,"Tiny window recovery");
  DocDel(d);
  d=UfmPage(&p,&other,&p,"Testing",ui,624,456);
  UfmExpect(d && !ui->tiny && ui->rows==13 && p.pos==2 && p.marked==2 &&
    ui->dark,"Restore selection and theme");
  DocDel(d);
  Free(ui);
  UfmFree(&other);
  UfmFree(&p);
  now=DirCur;
  UfmExpect(!StrCmp(old,now),"Preserve working folder");
  Free(old);
  Free(now);
  if (!UfmTestFailures) {
    e=FilesFind("B:/UfmTest",FUF_SINGLE);
    UfmExpect(e && UfmTree(e,NULL,UFM_REMOVE) && !FileFind("B:/UfmTest"),
      "Delete fixture tree");
    DirTreeDel(e);
  }
  "%d failures\n",UfmTestFailures;
  return UfmTestFailures;
}
