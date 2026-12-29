// Follow Terry A. Davis's Adam/Opt/Utils/LinkChk.HC. File names in a
// relative link belong to the directory containing the document.
I64 guide_pages,guide_links,guide_files,guide_registry,guide_errors;

Bool GuideFile(CDoc *doc,U8 *link)
{
  U8 *name=DocLinkFile(link);
  Bool ok;
  if (!name)
    return !StrNCmp(link,"HI:",3) && link[3];
  guide_files++;
  if (!StrCmp(link,"~/Registry.HC") || !StrCmp(link,"FI:~/Registry.HC")) {
    // The five links refer to a file created when the registry is saved.
    guide_registry++;
    ok=!StrCmp(name+1,":/Home/Registry.HC") ||
       !StrCmp(name+1,":/Home/Registry.HC.Z");
  } else {
    ok=FileFind(name,,FUF_JUST_FILES|FUF_Z_OR_NOT_Z|FUF_SCAN_PARENTS);
    if (ok && (!StrNCmp(link,"FF:",3) || !StrNCmp(link,"FA:",3)))
      ok=DocLinkChk(doc,link);
  }
  Free(name);
  return ok;
}

U0 GuidePage(U8 *path)
{
  CDoc *doc=DocRead(path,DOCF_NO_CURSOR);
  if (!doc) {
    "Cannot read %s\n",path;
    guide_errors++;
    return;
  }
  CDirContext *dirc=DirContextNew(path);
  CDocEntry *e;
  U8 *link;
  guide_pages++;
  for (e=doc->head.next;e!=doc;e=e->next) {
    if (link=DocEntryLink(doc,e)) {
      guide_links++;
      if (!GuideFile(doc,link)) {
        "Broken link %s %s\n",path,link;
        guide_errors++;
      }
      Free(link);
    } else if (e->type_u8==DOCT_ERROR) {
      "Document error %s %d\n",path,e->y;
      guide_errors++;
    }
  }
  DirContextDel(dirc);
  DocDel(doc);
}

U0 GuideList(U8 *mask,I64 flags=0)
{
  CDirEntry *d,*files=FilesFind(mask,flags|FUF_JUST_FILES);
  for (d=files;d;d=d->next) GuidePage(d->full_name);
  DirTreeDel(files);
}

U8 guide_report[STR_LEN];

guide_pages=guide_links=guide_files=guide_registry=guide_errors=0;
GuideList("::/Doc/*.DD*");
GuideList("::/Home/*.DD*",FUF_RECURSE);
GuideList("::/*.DD*");
StrPrint(guide_report,"Guide paths %d %d %d %d %d DONE\n",
         guide_pages,guide_links,guide_files,guide_registry,guide_errors);
"%s",guide_report;
