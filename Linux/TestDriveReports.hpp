#pragma once

static void VerifyDriveMap(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  vm.ResetDeadline(90s);
  test.enter_setup("U8 *rmap=CAlloc(BLK_SIZE);ClusAlloc(rv,,117,TRUE);");
  test.enter_setup("BlkRead(rv,rmap,rv->fat1,1);");
  test.enter_setup(R"("MAP %X %X %X\n",gr.dc->body,&Fs->pix_left,&Fs->pix_top;)");
  auto [body,left,top]=test.addresses("MAP ",{640*480,8,8});
  test.enter_setup("I64 rn=rv->size+rv->drv_offset-rv->data_area;");
  test.enter_setup(R"("BITS %X %X %X\n",rmap,&rn,rv;)");
  auto map=test.addresses("BITS ",{512,8,8});
  auto count=ReadPhysical<1>(vm,map[1])[0];
  Check(count>117 && count<=4096,"Unexpected RAM disk bitmap size");
  auto bits=ReadPhysical<64>(vm,map[0]);
  test.cmd("DrvView('A');");
  constexpr unsigned w=624,h=456;
  auto color=[&](unsigned i) {
    const auto c=i*count/(w*h);
    return bits[c/64]>>(c%64)&1 ? 1U : 15U;
  };
  uint64_t origin=0;
  test.wait([&](const auto &) {
    auto x=ReadPhysical<1>(vm,left)[0],y=ReadPhysical<1>(vm,top)[0];
    if (x>640-w || y>480-h)
      return false;
    origin=y*640+x;
    // The previous screen can already be white at the bottom right.
    // Wait for both the allocated prefix and the end of the last row.
    return ReadPhysical<1>(vm,body+origin,'b')[0]==color(0) &&
           ReadPhysical<1>(vm,body+origin+(h-1)*640+w-1,'b')[0]==color(w*h-1);
  },"Drive map did not reach both endpoint colors");
  const auto file=test.dir/"drive-map.raw";
  vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
             std::to_string(body)+R"(,"size":307200,"filename":")"+file.string()+R"("}})");
  auto pixels=FileRead(file);
  Check(pixels.size()==640*480,"Incomplete drive map");
  for (unsigned i=0;i<w*h;i++) {
    if (pixels[origin+i/w*640+i%w]!=color(i))
      throw std::runtime_error("Wrong drive map pixel "+std::to_string(i));
  }
  test.key("spc");
  test.cmd(R"(Free(rmap);"Map closed %d\n",Fs->cur_dv==Let2Drv('T');)");
  test.wait_text("Map closed 1");
  std::cout<<"Checked "<<w*h<<" drive map pixels against "<<count<<" clusters\n";
}

static void VerifyDriveReports(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.setup_ram_disk("v", 'A', 2047);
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
  VerifyDriveMap(test);
  // Caller names can push the end of PrintErr past the right edge of
  // the terminal. Count complete messages in the original document.
  test.cmd("I64 ReportErrors() {");
  test.cmd(R"(U8 *s=DocSave(DocPut),*p=s,*msg="File System Not Supported";)");
  test.cmd("I64 n=0;while (p=StrMatch(msg,p)) {n++;p+=StrLen(msg);}");
  test.cmd("Free(s);return n;}");
  test.cmd(R"(Cd("T:/Home");DocClear(,1);)");
  auto unsupported=[&](const char *name) {
    test.cmd(std::string("rv->fs_type=FSt_ISO9660;")+name+"('A');rv->fs_type=rfs;");
    test.wait_text("ERROR: File System");
    const auto prefix=std::string(name)+" reports ";
    test.enter_setup("\""+prefix+"%d DONE\\n\",ReportErrors;");
    test.wait_text(prefix+"2 DONE");
  };
  unsupported("DrvUnused");
  test.cmd(R"(U8 *rc=DirCur;"Report directory %s\n",rc;Free(rc);)");
  test.wait_text("Report directory T:/Home");
  test.cmd("DocClear(,1);");
  test.wait_text("T:/Home>");
  unsupported("DrvView");
  test.wait_text("T:/>");
  test.cmd("Unmount('A');");
  std::cout << "Original block device fields and free space report matched, "
            << report << "\n";
}
