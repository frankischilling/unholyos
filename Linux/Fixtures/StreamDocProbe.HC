#exe {
  CDoc *doc=DocNew;
  DocPrint(doc,"I64 StreamDocAnswer() { // comment\n"
               "$$FG,4$$\treturn\t(79 %% 37)+37;$$FG$$\n}\n");
  DocLock(doc);
  StreamDoc(doc);
  StreamPrint("#define STREAM_DOC_UNLOCKED %d\n",DocUnlock(doc));
  DocDel(doc);
};

"StreamDoc %d %d DONE\n",StreamDocAnswer,STREAM_DOC_UNLOCKED;
