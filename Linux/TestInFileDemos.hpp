#pragma once

constexpr const char *infile_demos[]{
  "InDir.IN","InEd.IN","InPopUp.HC","InPopUpWait.IN","InProfile.IN","InSetIP.HC",
};

static void VerifyInFileMouse(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.cmd("WinBorder(ON);WinHorz(1,62);WinVert(5,56);");
  test.cmd("I64 mx0=Fs->pix_left+Fs->scroll_x;");
  test.cmd("I64 my0=Fs->pix_top+Fs->scroll_y;");
  test.cmd(R"("Mouse origin %X %X %X\n",mx0,my0,Fs;)");
  const auto [x,y,task]=test.addresses("Mouse origin ",{1,1,1});
  test.cmd(test.reference ?
      R"(ExeFile("InSetIP.HC.Z");"Mouse end %d\n",6*7;)" :
      R"(ExeFile("InSetIP.HC");"Mouse end %d\n",6*7;)");
  test.wait_text("end 42");
  test.cmd("WinMax;");
  test.cmd(R"("Mouse result %X %X %X\n",ms.pos.x,ms.pos.y,ms.lb;)");
  const std::regex mouse_result(R"(Mouse result [0-9A-F]+ [0-9A-F]+ [0-9A-F]+)");
  const auto screen=test.visible(test.wait([&](const auto &cells) {
    const auto visible=CCharacterGraphicsTest::visible(cells);
    return std::regex_search(visible,mouse_result);
  },"InSetIP.HC did not report its final mouse position"));
  std::ofstream(test.dir/"in-set-ip.txt")<<screen;
  std::ostringstream result;
  result<<"Mouse result "<<std::uppercase<<std::hex<<x+20<<' '<<y+20<<" 0";
  Check(screen.find(result.str())!=std::string::npos,
        "InSetIP.HC did not reach its target or release the button");
  std::cout<<"InSetIP.HC reached its mouse target and released the button\n";
}

static void VerifyInFileProfile(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.cmd(R"(DocClear(,1);InFile("InProfile");)");
  test.wait_text("Collecting Data");
  test.wait_text("PRESS A KEY");
  test.key("spc");
  const auto screen=test.visible(test.wait_text("Total Time:"));
  std::ofstream(test.dir/"in-profile.txt")<<screen;
  Check(screen.find("Profiler Not Active")==std::string::npos &&
        screen.find("No Profiler Statistic")==std::string::npos,
        "InProfile.IN did not collect profiler samples");
  std::cout<<"InProfile.IN collected samples and printed a profiler report\n";
}

static void VerifyInFilePopUpWait(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(100s);
  test.cmd(R"("Wait task %X %X %X\n",&Fs->popup_task,&Fs->task_num,Fs;)");
  const auto [slot,num,task]=test.addresses("Wait task ");
  Check(num>=task && num-task<4096,"Invalid task number offset");
  test.cmd(R"("Wait mouse %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("Wait mouse ",{16,1,1});
  test.cmd(R"("Wait flags %X %X %X\n",&Fs->task_flags,Fs,Fs;)");
  const auto flags=test.addresses("Wait flags ",{4,1,1})[0];
  test.cmd(R"("Input task %X %X %X\n",&Fs->next_input_filter_task,Fs,Fs;)");
  const auto input_slot=test.addresses("Input task ")[0];
  Check(flags>=task && flags-task<4096,"Invalid input task flags offset");
  constexpr uint64_t taskf_idle=uint64_t{1}<<3;
  const auto offset=num-task;
  uint64_t previous=0;
  const auto wait_for_key=[&](std::string_view label) {
    return test.wait([&](const auto &cells) {
      const auto screen=CCharacterGraphicsTest::visible(cells);
      const auto start=screen.find(label);
      if (start==std::string::npos || screen.find("PRESS A KEY",start)==std::string::npos)
        return false;
      const auto input=ReadPhysical<1>(test.vm,input_slot)[0];
      return input!=task && test.in_memory(input,flags-task+8) &&
             (ReadPhysical<1>(test.vm,input+flags-task)[0]&taskf_idle);
    },"InPopUpWait.IN did not reach the next key prompt");
  };
  const auto run_dialogs=[&](auto finished) {
    for (unsigned i=0;i<=3;i++) {
      bool done=false;
      auto cells=test.wait([&](const auto &cells) {
        const auto screen=CCharacterGraphicsTest::visible(cells);
        if (finished(screen)) {
          done=true;
          return true;
        }
        const auto popup=ReadPhysical<1>(test.vm,slot)[0];
        if (!test.in_memory(popup,offset+8))
          return false;
        const auto number=ReadPhysical<1>(test.vm,popup+offset)[0];
        if (!number || number==previous || screen.find("YES")==std::string::npos ||
            screen.find("NO")==std::string::npos)
          return false;
        previous=number;
        return true;
      },"InPopUpWait.IN stalled before its next dialog or prompt",600);
      if (done)
        return test.visible(cells);
      if (i!=3) {
        const auto label=test.visible(cells).find("YES");
        test.click_pixel((label%81)*8+12,(label/81)*8+4,mouse);
      }
    }
    throw std::runtime_error("InPopUpWait.IN opened too many dialogs");
  };

  test.cmd(R"(DocClear(,1);InFile("InPopUpWait");)");
  wait_for_key("With Wait");
  test.key("x");
  const auto waited=run_dialogs([](const std::string &screen) {
    return screen.find("With No Wait PRESS A KEY")!=std::string::npos;
  });
  std::ofstream(test.dir/"in-popup-wait.txt")<<waited;
  const std::regex answers(R"(\n.? *0 *\n[\s\S]*\n.? *1 *\n[\s\S]*\n.? *2 *\n)");
  Check(std::regex_search(waited,answers),
        "TaskWait did not leave all three results in the terminal");
  wait_for_key("With No Wait");
  test.key("x");
  const auto no_wait=run_dialogs([&](const std::string &screen) {
    return screen.find("With No Wait")!=std::string::npos &&
           ReadPhysical<1>(test.vm,input_slot)[0]==task &&
           !ReadPhysical<1>(test.vm,slot)[0];
  });
  std::ofstream(test.dir/"in-popup-no-wait.txt")<<no_wait;
  std::cout<<"InPopUpWait.IN printed all three awaited results and finished both input paths\n";
}

static void VerifyInFileEditor(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(140s);
  const auto original=ReadText("Demo/InFile/InEd.DD");
  const auto first=original.find("0x00"),last=original.rfind("0xC5");
  Check(first!=std::string::npos && last!=std::string::npos,
        "InEd.DD is missing its first or last opcode");

  // An empty editor also accepts the macro. Check the input before sending it.
  const auto saved_prompt=test.prompt;
  test.prompt="T:/Demo/InFile>";
  test.prompt_command("CBlkDev *inbd=BlkDevNextFreeSlot('B',BDT_RAM);",true);
  test.prompt_command(R"(inbd->max_blk=1023;"Disk %d\n",BlkDevAdd(inbd,,0,1);)",true);
  test.wait_text("Disk 1");
  test.prompt_command(R"(I64 inz;U8 *ind=FileRead("InEd.DD.Z",&inz);)",true);
  test.prompt_command(R"("Read %d %d\n",!!ind,inz;)",true);
  test.wait_text("Read 1 "+std::to_string(original.size()));
  test.prompt_command("ind["+std::to_string(first+2)+"]='E';ind["+
                      std::to_string(last+2)+"]='E';",true);
  test.prompt_command(R"("Copy %d\n",!!FileWrite("B:/InEd.DD.Z",ind,inz);)",true);
  test.wait_text("Copy 1");
  test.prompt_command(R"(Free(ind);Cd("B:");)");
  test.prompt="B:/>";
  test.prompt_command(R"(ind=FileRead("InEd.DD.Z",&inz);)",true);
  test.prompt_command(R"("InEd task %X %X %X\n",&Fs->task_flags,ind,&inz;)",true);
  const auto [flags,data,count]=test.addresses("InEd task ",{4,original.size(),8});
  Check(ReadPhysical<1>(test.vm,count)[0]==original.size(),"Wrong InEd.DD copy size");
  auto expected=original;
  expected[first+2]=expected[last+2]='E';
  const auto copy=CaptureCompilerMemory(test.vm,test.dir/"in-ed-input.dd",data,expected.size());
  Check(!std::memcmp(copy.data(),expected.data(),expected.size()),"Wrong InEd.DD input");
  test.prompt_command("Free(ind);",true);
  test.prompt_command(R"(InFile("T:/Demo/InFile/InEd");)");
  test.wait([&](const auto &cells) {
    constexpr uint64_t taskf_filter_input=uint64_t{1}<<6;
    const auto screen=CCharacterGraphicsTest::visible(cells);
    return screen.find("0xC3")!=std::string::npos &&
           !(ReadPhysical<1>(test.vm,flags)[0]&taskf_filter_input);
  },"InEd.IN did not correct the last opcode in the editor",2400);
  test.key("ctrl-s");
  test.key("shift-esc");
  test.wait_text("B:/>");

  test.prompt_command(R"(ind=FileRead("B:/InEd.DD.Z",&inz);)",true);
  test.prompt_command(R"("InEd file %X %X %X\n",ind,&inz,&ind;)",true);
  const auto fields=test.addresses("InEd file ",{1,8,8});
  const auto size=ReadPhysical<1>(test.vm,fields[1])[0];
  Check(size && size<=8192 && test.in_memory(fields[0],size),
        "Invalid saved InEd.DD");
  const auto bytes=CaptureCompilerMemory(test.vm,test.dir/"in-ed-saved.dd",
                                         fields[0],size);
  const std::string saved(bytes.begin(),bytes.end());
  constexpr std::string_view hex="0123456789ABCDEF";
  size_t pos=0;
  for (unsigned i=0;i<194;i++) {
    pos=saved.find("0x",pos);
    // The last two Find Next commands wrap to the beginning of the file.
    const unsigned number=i<2 ? 194+i : i;
    Check(pos!=std::string::npos && pos+3<saved.size() &&
          saved[pos+2]==hex[number>>4] && saved[pos+3]==hex[number&15],
          "InEd.IN saved an incorrect opcode sequence");
    pos+=4;
  }
  Check(saved.find("0x",pos)==std::string::npos,"InEd.IN saved extra opcodes");
  test.prompt_command(R"(Free(ind);Cd("::/Demo/InFile");)");
  test.wait_text("T:/Demo/InFile>");
  test.prompt=saved_prompt;
  std::cout<<"InEd.IN renumbered the writable copy, including the two wrapped edits\n";
}

static void VerifyInFileDemos(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(90s);
  test.cmd(R"(WinMax;AutoComplete(0);Cd("::/Demo/InFile");)");
  constexpr auto prompt="T:/Demo/InFile>";
  test.wait_text(prompt);

  test.cmd(R"(DocClear(,1);InFile("InDir");)");
  test.wait_text("Press a letter to complete the mask");
  test.key("i");
  const auto directory=test.visible(test.wait([&](const auto &cells) {
    const auto screen=CCharacterGraphicsTest::visible(cells);
    const auto mask=screen.find(R"(Dir("*.i*");)");
    const auto listing=screen.rfind("Directory of T:/Demo/InFile");
    return mask!=std::string::npos && listing!=std::string::npos &&
           listing>mask && screen.rfind(prompt)>listing;
  },"InDir.IN did not run the directory command"));
  std::ofstream(test.dir/"in-dir.txt")<<directory;
  std::cout<<"InDir.IN accepted a key and ran the filtered directory command\n";

  test.vm.ResetDeadline(90s);
  test.cmd(test.reference ?
      R"(DocClear(,1);ExeFile("InPopUp.HC.Z");"Pop-up finished %d\n",6*7;)" :
      R"(DocClear(,1);ExeFile("InPopUp.HC");"Pop-up finished %d\n",6*7;)");
  const auto popup=test.visible(test.wait_text("Pop-up finished 42"));
  std::ofstream(test.dir/"in-popup.txt")<<popup;
  Check(popup.find("PopUp #1:1")!=std::string::npos &&
        popup.find("PopUp #2:0")!=std::string::npos,
        "InPopUp.HC did not return from both dialogs");
  std::cout<<"InPopUp.HC sent input to both dialogs\n";
  VerifyInFileMouse(test);
  VerifyInFileProfile(test);
  VerifyInFileEditor(test);
  VerifyInFilePopUpWait(test);
}
