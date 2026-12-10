U8 *web_log_sample=
  "192.0.2.11 - - [05/Jun/2017:12:30:00 -0430] \"GET /TOS_Distro.ISO HTTP/1.1\" 200 16000000 \"Direct\" \"Tester\"\n"
  "192.0.2.11 - - [05/Jun/2017:12:31:00 -0430] \"GET /TOS_Distro.ISO HTTP/1.1\" 200 16000000 \"Direct\" \"Tester\"\n"
  "198.51.100.42 - - [05/Jun/2017:12:32:00 -0430] \"GET /TOS_Distro.ISO HTTP/1.1\" 200 16000000 \"Other\" \"Tester\"\n"
  "203.0.113.4 - - [05/Jun/2017:12:33:00 -0430] \"GET /Robot HTTP/1.1\" 200 32 \"Direct\" \"Tester\"\n"
  "203.0.113.4 - - [05/Jun/2017:12:34:00 -0430] \"GET /TOS_Distro.ISO HTTP/1.1\" 200 16000000 \"Other\" \"Tester\"\n"
  "203.0.113.8 - - [05/Jun/2017:12:35:00 -0430] \"HEAD /TOS_Distro.ISO HTTP/1.1\" 200 16000000 \"Other\" \"Tester\"\n";

U0 WebLogSetup()
{
  CBlkDev *bd=BlkDevNextFreeSlot('B',BDT_RAM);
  U8 *run="#include \"B:/WebLog/WebLogRep.HC\"\n"
    "WebLogRep(\"B:/WebLog/*.log*\",\"B:/LogReport.DD.Z\");\n";
  bd->max_blk=511;
  BlkDevAdd(bd,,FALSE,TRUE);
  DirMk("B:/WebLog");
  if (FileWrite("B:/Report.HC",run,StrLen(run)) &&
      FileWrite("B:/WebLog/Probe.log",web_log_sample,StrLen(web_log_sample)))
    "Web log setup 42\n";
}
