// Check Terry A. Davis's Adam/DolDoc/DocWidgetWiz.HC and DocFind.HC.
// The original DVD supplies the expected value for each member list.
U64 WidgetBytes(U64 h,U8 *s)
{
  if (s)
    while (*s)
      h=h*33+*s++;
  return h*33;
}

U64 WidgetMembers(CHashClass *c)
{
  U64 h=1;
  CMemberLst *m;
  for (m=c->member_lst_and_root;m;m=m->next) {
    h=WidgetBytes(h,m->str);
    h=h*33+m->offset;
    h=h*33+m->size;
    h=WidgetBytes(h,MemberMetaData("format",m));
  }
  return h;
}

Bool WidgetClass(U8 *name,I64 row,I64 bytes,U64 fields)
{
  CHashClass *c=HashFind(name,Fs->hash_table,HTT_CLASS);
  U8 *link=MStrPrint("MN:%s",name),*file=NULL,*line;
  U8 *path="/Adam/DolDoc/DocWidgetWiz.HC",*idx="DolDoc/Misc";
  I64 num=0;
  Bool ok=FALSE;
  if (!StrCmp(name,"CEdLineGoTo")) {
    path="/Adam/DolDoc/DocFind.HC";
    idx="DolDoc/Editor";
  }
  if (c && !(c->type&HTF_PUBLIC) && c->size==bytes &&
        c->idx && !StrCmp(c->idx,idx) && c->src_link && StrMatch(path,c->src_link) &&
        EdLinkCvt(link,&file,,&num,EDF_BAIL)==LK_FILE_LINE &&
        file && StrMatch(path,file) && num==row) {
    line=DocLineRead(file,num);
    ok=line && StrMatch(name,line) && WidgetMembers(c)==fields;
    Free(line);
  }
  if (!ok) "Widget mismatch %s\n",name;
  Free(file);
  Free(link);
  return ok;
}

U0 WidgetRecords()
{
  I64 n=0;
  n+=WidgetClass("CEdFileLink",32,2067,0x1D59638196E12159);
  n+=WidgetClass("CEdFileAnchorLink",45,2067,0xA5B8035064A3B088);
  n+=WidgetClass("CEdFileFindLink",58,2067,0x3AAA7FD0D902CE2B);
  n+=WidgetClass("CEdFileLineLink",71,2067,0x21E4B9A026DCB13D);
  n+=WidgetClass("CEdManPageLink",84,2067,0xB66FAAC4D478CA39);
  n+=WidgetClass("CEdAddrLink",97,2067,0xD83BCC5497146C1);
  n+=WidgetClass("CEdPlaceAnchor",110,2067,0xDBD76B425783A35A);
  n+=WidgetClass("CEdBibleLink",123,2067,0xD814CAF3DA0F4BA8);
  n+=WidgetClass("CEdDefLink",137,2067,0x9F57C4F1D7441390);
  n+=WidgetClass("CEdProject",150,2067,0x1D59638196E12159);
  n+=WidgetClass("CEdPageSetting1",435,513,0x4C241428E03229EB);
  n+=WidgetClass("CEdPageSetting2",441,513,0xFE714C407F438CFC);
  n+=WidgetClass("CEdText",509,3081,0x990A4EE0A8319908);
  n+=WidgetClass("CEdSong",567,1024,0x73C2E19363329134);
  n+=WidgetClass("CEdHtmlCode",581,512,0x5C1FED5AEFE3AE81);
  n+=WidgetClass("CEdMacroMenu",594,3082,0xF90B53B30869C19C);
  n+=WidgetClass("CEdBttn",664,1544,0x9BA348BE10A7DE65);
  n+=WidgetClass("CEdCursorMovement",724,1033,0xC66729DA04C51704);
  n+=WidgetClass("CEdDataNum",769,524,0xCAA0037000736B58);
  n+=WidgetClass("CEdDataStr",779,524,0x30927D0F10D270D4);
  n+=WidgetClass("CEdCheckBox",835,521,0x982D9FDC678C563E);
  n+=WidgetClass("CEdLst",862,1033,0xEA47428ED7E0F1DA);
  n+=WidgetClass("CEdHexEd",898,18,0x8181E7A875AF20B1);
  n+=WidgetClass("CEdBin",922,1552,0x42902B4517CB181B);
  n+=WidgetClass("CEdTree",959,521,0x2A4EB838F0D66BCA);
  n+=WidgetClass("CEdMacroSprite",1076,1027,0x5326F6B190CE9924);
  n+=WidgetClass("CEdMenuSprite",1085,1027,0x784BFE3C9D31BD50);
  n+=WidgetClass("CEdLineGoTo",573,8,0x96A8EB17F63F4EF0);
  "Widget records %d DONE\n",n;
}
WidgetRecords;
