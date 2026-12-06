#pragma once

static void VerifyDriveReports(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.enter_setup("CBlkDev *v=BlkDevNextFreeSlot('A',BDT_RAM);");
  test.enter_setup("v->max_blk=2047;BlkDevAdd(v,,FALSE,TRUE);");
  test.enter_setup("CDoc *r=DocNew,*old=Fs->put_doc;");
  test.cmd("U0 RRun(U8 *name) {");
  test.cmd("DocClear(r,1);Fs->put_doc=r;ExeFile(name);Fs->put_doc=old;}");
  test.enter_setup(test.reference ? R"(RRun("::/Demo/Dsk/BlkDevRep.HC.Z");)"
                                  : R"(RRun("::/Demo/Dsk/BlkDevRep.HC");)");
  test.cmd("U8 *rt=DocSave(r);");
  test.cmd(R"(Bool r_ok=!!StrMatch("RAM_dsk",rt)&&!!StrMatch("max_blk",rt);)");
  test.cmd(R"("Block report %d\n",r_ok;)");
  test.wait_text("Block report 1");
  test.cmd("Free(rt);DocDel(r);DocClear(,1);");
  test.enter_setup(test.reference
                       ? R"(ExeFile("::/Demo/Dsk/UnusedSpaceRep.HC.Z");)"
                       : R"(ExeFile("::/Demo/Dsk/UnusedSpaceRep.HC");)");
  const std::regex free_line(R"(A: +[0-9]+\.[0-9]{3}% Free)");
  std::string report;
  test.wait(
      [&](const auto &cells) {
        const auto text = test.visible(cells);
        std::smatch match;
        if (!std::regex_search(text, match, free_line))
          return false;
        report = match.str();
        return true;
      },
      "Free space report omitted the RAM drive");

  test.cmd("CDrv *rv=Let2Drv('A');I64 rfs=rv->fs_type;");
  test.cmd("rv->fs_type=FSt_ISO9660;DrvUnused('A');rv->fs_type=rfs;");
  constexpr std::string_view unsupported = "File System Not Supported";
  test.wait(
      [&](const auto &cells) {
        const auto text = test.visible(cells);
        const auto first = text.find(unsupported);
        return first != std::string::npos &&
               text.find(unsupported, first + unsupported.size()) !=
                   std::string::npos;
      },
      "DrvUnused did not print both TempleOS diagnostics");
  test.cmd(R"(U8 *rc=DirCur;"Report directory %s\n",rc;Free(rc);)");
  test.wait_text("Report directory T:/Home");
  test.cmd("Unmount('A');");
  std::cout << "Original block device fields and free space report matched, "
            << report << "\n";
}
