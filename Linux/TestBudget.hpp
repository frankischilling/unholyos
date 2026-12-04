#pragma once

static void VerifyBudget(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(150s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd("CBlkDev *bdgt=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd(R"(bdgt->max_blk=4095;BlkDevAdd(bdgt,,0,1);HomeSet("B:/");)");
  test.cmd(R"("BGT %X %X %X\n",&Fs->put_doc,&Fs->display_doc,Fs;)");
  const auto slots=test.addresses("BGT ");
  const auto put=slots[0],display=slots[1];
  const auto read=[&](uint64_t addr) { return ReadPhysical<1>(test.vm,addr)[0]; };
  const auto terminal=read(put);
  const auto terminal_display=read(display);
  const auto wait_ledger=[&] {
    test.wait([&](const auto &) {
      const auto doc=read(display);
      return doc!=terminal_display && doc==read(put) &&
             test.in_memory(doc,sizeof(CDoc)) &&
             read(doc+offsetof(CDoc,user_put_key));
    }, "The original Budget document did not open",480);
  };
  const auto wait_terminal=[&] {
    test.wait([&](const auto &) {
      return read(put)==terminal && read(display)==terminal_display;
    }, "Budget did not restore the terminal");
  };

  test.cmd(R"(ExeFile("T:/Apps/Budget/Run.HC.Z");)");
  wait_ledger();
  test.snapshot("budget-empty");

  test.key("n");
  test.wait_text("Credit (from) Acct");
  test.key("delete");
  test.type("02/26/24");
  test.key("tab");
  test.key("ctrl-left");
  test.key("tab");
  for (int col=0;col<10;col++)
    test.key("delete");
  test.type("12.50");
  test.key("ctrl-right");
  test.key("tab");
  test.type("BANK");
  test.key("tab");
  test.type("CASH");
  test.key("tab");
  test.type("Qemu ledger");
  test.wait_text("Qemu ledger");
  test.snapshot("budget-entry-form");
  test.key("esc");
  test.wait([&](const auto &cells) {
    const auto text=test.visible(cells);
    return text.find("Qemu ledger")!=std::string::npos &&
           text.find("Credit (from) Acct")==std::string::npos;
  }, "Budget did not add the entry to the ledger");
  test.snapshot("budget-entry");
  test.key("esc");
  wait_terminal();

  test.cmd("I64 bgsize,bgattr;");
  test.cmd(R"(U8 *bgdata=FileRead("~/Budget/Bgt.DATA.Z",&bgsize,&bgattr);)");
  test.cmd(R"("BGTFILE %X %X %X\n",bgdata,&bgsize,&bgattr;)");
  const auto [data,size,attr]=test.addresses("BGTFILE ",{48,8,8});
  Check(read(size)==48 && (read(attr)&RS_ATTR_COMPRESSED),
        "Budget did not save one packed ledger entry in the compressed file");
  const auto file=CaptureCompilerMemory(test.vm,test.dir/"budget-entry.raw",data,48);
  // The pinned DVD's record for 02/26/24, BANK to CASH, and 12.50.
  Check(ReadLE(file,0,8)==1 && ReadLE(file,8,8)==0x000B47EA00000000ULL &&
            ReadLE(file,16,4)==0 && ReadLE(file,20,4)==10 &&
            ReadLE(file,24,4)==1 && ReadLE(file,28,4)==11 &&
            ReadLE(file,32,8)==0x4029000000000001ULL &&
            ReadLE(file,40,8)==0,
        "Saved Budget record differs from the pinned DVD");
  test.cmd("Free(bgdata);Budget;");
  wait_ledger();
  test.wait_text("Qemu ledger");
  test.snapshot("budget-reopened");
  test.key("shift-esc");
  wait_terminal();
  std::cout << "Budget added, saved, and reloaded one entry from the original forms\n";
}
