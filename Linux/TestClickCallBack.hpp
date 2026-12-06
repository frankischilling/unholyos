#pragma once

static void VerifyClickCallBack(CCharacterGraphicsTest &test)
{
  auto &vm=test.vm;
  test.cmd("WinMax;AutoComplete(0);");
  test.enter_setup(R"("CBM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("CBM ",{16,1,1});
  test.enter_setup(R"("CBT %X %X %X\n",&scrncast.snd_head,&scrncast.ona,&cnts.jiffies;)");
  const auto [head,ona,jiffies]=test.addresses("CBT ",{sizeof(CSndData),1,8});
  test.enter_setup("ScrnCast(1,1);");
  test.enter_setup(R"(Cd("T:/Demo/DolDoc");)");
  test.wait_text("T:/Demo/DolDoc>");
  test.enter_setup("DocClear(,1);");
  const auto first=ReadPhysical<1>(vm,jiffies)[0];
  test.enter_setup(test.reference ? R"(ExeFile("ClickCallBack.HC.Z");)" :
                                    R"(ExeFile("ClickCallBack.HC");)");

  for (int i=3;i>0;i--) {
    const auto heading="Click "+std::to_string(i)+" more times";
    size_t button=std::string::npos;
    test.wait([&](const auto &cells) {
      const auto screen=test.visible(cells);
      const auto start=screen.find(heading);
      if (start==std::string::npos)
        return false;
      button=screen.find("Jiffies",start+heading.size());
      while (button!=std::string::npos && button>=8 &&
             screen.compare(button-8,8,"Current ")==0)
        button=screen.find("Jiffies",button+7);
      return button!=std::string::npos;
    },"ClickCallBack did not open its Jiffies button");
    test.click_cell(button,mouse);
  }

  std::vector<uint64_t> ticks;
  const std::regex reported(R"(Current Jiffies:([0-9]+))");
  const auto screen=test.visible(test.wait([&](const auto &cells) {
    ticks.clear();
    const auto visible=test.visible(cells);
    for (std::sregex_iterator i(visible.begin(),visible.end(),reported),end;i!=end;++i)
      ticks.push_back(std::stoull((*i)[1]));
    return ticks.size()==3 && visible.find("Click Me")!=std::string::npos;
  },"ClickCallBack did not report all three callback results"));
  Check(first<=ticks[0] && ticks[0]<ticks[1] && ticks[1]<ticks[2] &&
        ticks[2]<=ReadPhysical<1>(vm,jiffies)[0],"Invalid Jiffies callback results");

  constexpr auto last_offset=offsetof(CSndData,last),note_offset=offsetof(CSndData,ona);
  const auto last=ReadPhysical<1>(vm,head+last_offset)[0];
  Check(test.in_memory(last,sizeof(CSndData)),"Invalid starting sound queue");
  test.click_cell(screen.find("Click Me"),mouse);
  test.wait([&](const auto &) {
    return ReadPhysical<1>(vm,head+last_offset)[0]!=last &&
           !ReadPhysical<1>(vm,ona,'b')[0];
  },"ClickCallBack did not finish its sound");
  const Bytes expected{62,63,63,64,65,66,66,67,68,68,69,69,70,70,71,71,72,72,73,73,0};
  Bytes notes;
  auto prev=last;
  auto timestamp=ReadPhysical<1>(vm,last+offsetof(CSndData,tS))[0];
  for (auto node=ReadPhysical<1>(vm,last)[0];node!=head;) {
    Check(test.in_memory(node,sizeof(CSndData)) && notes.size()<expected.size(),
          "Invalid ClickCallBack sound queue");
    const auto [next,back,time]=ReadPhysical<3>(vm,node);
    Check(back==prev && time>=timestamp,"ClickCallBack sound queue is out of order");
    notes.push_back(ReadPhysical<1>(vm,node+note_offset,'b')[0]);
    prev=node;
    timestamp=time;
    node=next;
  }
  Check(notes==expected,"ClickCallBack sound differs from the stock DVD");
  std::ofstream out(test.dir/"click-callback-notes.bin",std::ios::binary);
  out.write(reinterpret_cast<const char *>(notes.data()),notes.size());
  test.cmd(R"(ScrnCast(0,1);"Callback result %d\n",6*7;)");
  test.wait_text("Callback result 42");
  std::cout<<"ClickCallBack returned three tick counts and played the stock sound sweep\n";
}
