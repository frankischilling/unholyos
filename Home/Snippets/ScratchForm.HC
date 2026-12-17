// ScratchForm.HC
// Collects a title, path, and notes and prints a linked DolDoc entry.

class SnippetProjectFields
{
  U8 title[48] format "$$DA-P,A=\"Title:%s\"$$\n";
  U8 path[192] format "$$DA-P,A=\"File:%s\"$$\n";
  U8 notes[120] format "$$DA-P,A=\"Notes:%s\"$$\n";
};

Bool ScratchForm()
{
  SnippetProjectFields fields;
  U8 *path;
  CDoc *doc;

  MemSet(&fields,0,sizeof(SnippetProjectFields));
  if (!PopUpForm(&fields))
    return FALSE;
  if (!fields.title[0] || !fields.path[0]) {
    "Enter a title and a file path.\n";
    return FALSE;
  }
  path=FileNameAbs(fields.path);
  if (!path) {
    "Unable to resolve project path.\n";
    return FALSE;
  }
  doc=DocPut();
  DocPrint(doc,"$$LK,\"%$$Q\",A=\"FI:%$$Q\"$$\n",fields.title,path);
  if (fields.notes[0])
    DocPrint(doc,"$$TX,\"%$$Q\"$$\n",fields.notes);
  Free(path);
  return TRUE;
}
