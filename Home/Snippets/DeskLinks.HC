// DeskLinks.HC
// Prints a DolDoc launch page with clickable file links.

U0 DeskLink(U8 *label,U8 *path)
{
  U8 *full_name=FileNameAbs(path);

  if (!full_name) {
    "Unable to resolve link target\n";
    return;
  }
  // Use \d so a save in the DolDoc editor preserves the source.
  DocPrint(DocPut(),"\dLK,\"%\dQ\",A=\"FI:%\dQ\"\d\n",label,full_name);
  Free(full_name);
}

U0 DeskLinks()
{
  DocPrint(DocPut(),"\dCYAN\dUnholyOS desk\dFG\d\n");
  DeskLink("Boot guide","::/Doc/Boot.DD");
  DeskLink("Date and time demo","::/Demo/DateTime.HC");
  DeskLink("HolyC print demo","::/Demo/Print.HC");
}
