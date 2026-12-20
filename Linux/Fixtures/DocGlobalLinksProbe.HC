// Terry A. Davis's Kernel/KGlbls.HC has several shared declarations.
// Follow each name to the line where its own declarator appears.
Bool GlobalLink(U8 *name,I64 row)
{
  U8 *link=MStrPrint("MN:%s",name),*file=NULL,*text;
  I64 line=0;
  Bool ok=FALSE;

  if (EdLinkCvt(link,&file,,&line,EDF_BAIL)==LK_FILE_LINE &&
      file && StrMatch("/Kernel/KGlbls.HC",file) && line==row) {
    text=DocLineRead(file,line);
    if (text && StrMatch(name,text)) ok=TRUE;
    Free(text);
  }
  if (!ok) "Missing %s at %s,%d\n",name,file,line;
  Free(file);
  Free(link);
  return ok;
}

U0 GlobalLinks()
{
  I64 bits=0;
  if (GlobalLink("sys_macro_head",4)) bits|=1<<0;
  if (GlobalLink("sys_macro_task",5)) bits|=1<<1;
  if (GlobalLink("sys_clip_doc",6)) bits|=1<<2;
  if (GlobalLink("sys_winmgr_task",11)) bits|=1<<3;
  if (GlobalLink("sys_task_being_scrn_updated",11)) bits|=1<<4;
  if (GlobalLink("rev_bits_table",12)) bits|=1<<5;
  if (GlobalLink("set_bits_table",13)) bits|=1<<6;
  if (GlobalLink("local_time_offset",14)) bits|=1<<7;
  if (GlobalLink("sys_os_version",16)) bits|=1<<8;
  if (GlobalLink("acd",18)) bits|=1<<9;
  if (GlobalLink("ac",19)) bits|=1<<10;
  if (GlobalLink("blkdev",20)) bits|=1<<11;
  if (GlobalLink("cnts",21)) bits|=1<<12;
  if (GlobalLink("dbg",22)) bits|=1<<13;
  if (GlobalLink("dev",23)) bits|=1<<14;
  if (GlobalLink("text",30)) bits|=1<<15;
  if (GlobalLink("fp_getstr2",32)) bits|=1<<16;
  if (GlobalLink("fp_update_ctrls",33)) bits|=1<<17;
  if (GlobalLink("fp_doc_put",34)) bits|=1<<18;
  if (GlobalLink("fp_set_std_palette",35)) bits|=1<<19;
  "Global links %X DONE\n",bits;
}

GlobalLinks;
