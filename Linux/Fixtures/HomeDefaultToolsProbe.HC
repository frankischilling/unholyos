Bool HomeFileBytes(U8 *name,U8 *expected)
{
  I64 size;
  U8 *data=FileRead(name,&size);
  Bool okay=data && size==StrLen(expected) && !MemCmp(data,expected,size);
  Free(data);
  return okay;
}

U0 HomeBootProbe()
{
  "Home boot paths %d\n",!StrCmp(KERNEL_BIN_C,"Kernel.BIN.C") &&
      !StrCmp(BOOT_DIR,"/0000Boot") &&
      !StrCmp(BOOT_DIR_KERNEL_BIN_C,"/0000Boot/0000Kernel.BIN.C") &&
      !StrCmp(BOOT_DIR_BOOTMHD2_BIN_C,"/0000Boot/BootMHD2.BIN.C") &&
      !StrCmp(BOOT_DIR_OLDMBR_BIN_C,"/0000Boot/OldMBR.BIN.C");
}

U0 HomeFindProbe()
{
  CBlkDev *ram;
  U8 *root="B:/HomeRoot.HC",*sub="B:/HomeProbe/HomeSub.HC",
     *text="UNHOME_NEEDLE unhome_needle UNHOME_NEEDLEx ROOT_TARGET DIR_TARGET\n";
  I64 f,r,fd,rd,rr,dr;
  if (!Let2Drv('B',FALSE)) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=4095;
    BlkDevAdd(ram,,FALSE,TRUE);
  }
  DirMk("B:/HomeProbe");
  FileWrite(root,text,StrLen(text));
  FileWrite(sub,text,StrLen(text));
  Cd("B:/HomeProbe");
  f=F("UNHOME_NEEDLE");
  r=R("UNHOME_NEEDLE");
  fd=FD("UNHOME_NEEDLE");
  rd=RD("UNHOME_NEEDLE");
  rr=R("ROOT_TARGET","ROOT_NEW","+a+l-i");
  dr=RD("DIR_TARGET","DIR_NEW","+a+l-i");
  "Home find %d %d %d %d %d %d %d %d\n",f,r,fd,rd,rr,dr,
    HomeFileBytes(root,"UNHOME_NEEDLE unhome_needle UNHOME_NEEDLEx ROOT_NEW DIR_TARGET\n"),
    HomeFileBytes(sub,"UNHOME_NEEDLE unhome_needle UNHOME_NEEDLEx ROOT_NEW DIR_NEW\n");
}

Bool HomeKeyDesc(I64 ch,I64 sc,U8 *expected)
{
  KeyDescSet("");
  PutKey(ch,sc|SCF_ALT|SCF_KEY_DESC);
  return !StrCmp(keydev.desc,expected);
}

U0 HomeKeyProbe()
{
  I64 bits=0;
  CKeyDevEntry *key=keydev.put_key_head.next;
  if (key->priority==0x20000000 && key->flags==KDF_HAS_DESCS &&
      key->put_key==&MyPutKey && key->put_s==&MyPutS &&
      key->next->priority==0x40000000)
    bits|=1;
  if (HomeKeyDesc(0,SC_F1,"Dol /PURPLE") &&
      HomeKeyDesc(0,SC_F1|SCF_SHIFT,"Dol /LTPURPLE") &&
      HomeKeyDesc(0,SC_F2,"Dol /RED") &&
      HomeKeyDesc(0,SC_F2|SCF_SHIFT,"Dol /LTRED") &&
      HomeKeyDesc(0,SC_F3,"Dol /GREEN") &&
      HomeKeyDesc(0,SC_F3|SCF_SHIFT,"Dol /LTGREEN") &&
      HomeKeyDesc(0,SC_F4,"Dol /BLUE") &&
      HomeKeyDesc(0,SC_F4|SCF_SHIFT,"Dol /Default Color"))
    bits|=2;
  if (HomeKeyDesc(0,SC_F7,"Cmd /TimeIns") &&
      HomeKeyDesc(0,SC_F7|SCF_SHIFT,"") &&
      HomeKeyDesc('a',0,"Cmd /AutoComplete On") &&
      HomeKeyDesc('A',SCF_SHIFT,"Cmd /AutoComplete Off") &&
      HomeKeyDesc('h',0,"Cmd /WinTileHorz") &&
      HomeKeyDesc('m',0,"Cmd /WinMax") &&
      HomeKeyDesc('v',0,"Cmd /WinTileVert"))
    bits|=4;
  if (HomeKeyDesc('l',0,"Edit/Put Link to Cur Pos on Clip") &&
      HomeKeyDesc('L',SCF_SHIFT,"Edit/Place Anchor, Put Link to Clip") &&
      HomeKeyDesc('9',0,"Dol /Indent 5") &&
      HomeKeyDesc('0',0,"Dol /Unindent 5"))
    bits|=8;
  if (!MyPutS("pass through") && !MyPutKey('a',0) &&
      !MyPutKey('a',SCF_ALT|SCF_CTRL) && !MyPutKey('x',SCF_ALT) &&
      MyPutKey(0,SC_F7|SCF_ALT|SCF_SHIFT))
    bits|=16;
  "Home keys %X\n",bits;
}

U0 HomeDocProbe()
{
  CDoc *old_doc=DocPut,*doc=DocNew("B:/HomeProbe/HomeSub.HC");
  U8 *body,*clip,glyphs[5];
  I64 size,bits=0;
  glyphs[0]=0xE3;
  glyphs[1]=0xE9;
  glyphs[2]=0xE8;
  glyphs[3]=0xEA;
  glyphs[4]=0;
  doc->flags|=DOCF_COLOR_NAMES;
  Fs->put_doc=doc;
  PutKey(0,SCF_ALT|SC_F1);
  PutS("violet");
  PutKey('1',SCF_ALT);
  PutKey('2',SCF_ALT);
  PutKey('3',SCF_ALT);
  PutKey('4',SCF_ALT);
  PutKey('9',SCF_ALT);
  PutKey('0',SCF_ALT);
  PutKey(0,SCF_ALT|SC_F7);
  body=DocSave(doc,&size);
  if (StrFind("$$PURPLE$$violet",body))
    bits|=1;
  if (StrFind(glyphs,body))
    bits|=2;
  if (StrFind("$$ID,5$$$$ID,-5$$",body))
    bits|=4;
  if (StrFind("$$IV,1$$----",body) && StrFind("----$$IV,0$$",body))
    bits|=8;
  Free(body);
  PutKey('l',SCF_ALT);
  clip=DocSave(sys_clip_doc,&size);
  if (StrFind("FL:B:/HomeProbe/HomeSub.HC,",clip))
    bits|=16;
  Free(clip);
  PutKey('L',SCF_ALT|SCF_SHIFT);
  body=DocSave(doc,&size);
  clip=DocSave(sys_clip_doc,&size);
  if (StrFind("<TODO>",body) && StrFind("ANC",body) &&
      StrFind("FA:B:/HomeProbe/HomeSub.HC,ANC",clip))
    bits|=32;
  Free(body);
  Free(clip);
  Fs->put_doc=old_doc;
  DocDel(doc);
  doc=DocNew(BIBLE_FILENAME);
  Fs->put_doc=doc;
  doc->cur_entry->y=299;
  PutKey('l',SCF_ALT);
  clip=DocSave(sys_clip_doc,&size);
  if (StrFind("BF:Genesis,1:1",clip))
    bits|=64;
  Free(clip);
  Fs->put_doc=old_doc;
  DocDel(doc);
  "Home doc %X\n",bits;
}

U0 HomeMemoryProbe()
{
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  U8 *report;
  Fs->put_doc=doc;
  MemRep;
  Fs->put_doc=saved;
  report=DocSave(doc);
  "Home memory report %d\n",!!StrMatch("Low Memory",report) &&
      !!StrMatch("HeapCtrls",report) && !!StrMatch("FPU",report);
  Free(report);
  DocDel(doc);
}
