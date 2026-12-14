#pragma once

#include "../Adam/AMathODE.UHPP"
#include <optional>

static void VerifySpan(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  // Keep the stock key intervals while entering the RAM disk and address queries.
  const bool quick=test.quick_commands;
  test.quick_commands=false;
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd("CBlkDev *spbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.cmd(R"(spbd->max_blk=4095;BlkDevAdd(spbd,,0,1);HomeSet("B:/");)");
  test.cmd(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MOUSE ",{16,1,1});
  test.cmd(R"("SPAN %X %X %X\n",&Fs->next_ode,&Fs->draw_it,&Fs->animate_task;)");
  const auto [head,draw,animate]=test.addresses("SPAN ");
  test.quick_commands=quick;
  const auto read=[&](uint64_t addr) { return ReadPhysical<1>(test.vm,addr)[0]; };
  const auto old_ode=read(head),old_draw=read(draw),old_animate=read(animate);
  test.cmd(test.reference ? R"(ExeFile("T:/Apps/Span/Run.HC.Z");)" :
                            R"(ExeFile("T:/Apps/Span/Run.HC");)");
  test.wait_text("Build a bridge to hold-up the");
  const auto menu=test.visible(test.wait_text("OKAY"));
  test.click_cell(menu.find("OKAY")+1,mouse);
  // Init() links the new ODE before Refresh(2) and SpanLoad/SpanBridge1Init.
  // A monitor read can also cross QueIns or SpanDel while the VM is running.
  const auto count=[&](uint64_t list)->std::optional<unsigned> {
    unsigned n=0;
    auto prev=list;
    for (auto p=read(list);p!=list;p=read(p)) {
      if (n>=64 || !test.in_memory(p,16) || read(p+8)!=prev)
        return std::nullopt;
      prev=p;
      n++;
    }
    if (read(list+8)!=prev)
      return std::nullopt;
    return n;
  };
  const auto bridge_ready=[&](unsigned mass_count,unsigned spring_count) {
    const auto current=read(head);
    if (current==old_ode || !test.in_memory(current,sizeof(CMathODE)))
      return false;
    return count(current+offsetof(CMathODE,next_mass))==mass_count &&
           count(current+offsetof(CMathODE,next_spring))==spring_count &&
           read(head)==current;
  };
  test.wait([&](const auto &) {
    return read(draw)!=old_draw && read(animate)!=old_animate && bridge_ready(15,0);
  },"Span did not initialize its simulation with the original bridge");
  const auto ode=read(head);
  const auto masses=ode+offsetof(CMathODE,next_mass),springs=ode+offsetof(CMathODE,next_spring);
  test.click_pixel(200,240,mouse);
  test.wait([&](const auto &) { return count(masses)==16; },"Span did not place a mass");
  test.click_pixel(300,240,mouse);
  test.wait([&](const auto &) { return count(masses)==17; },"Span did not place the second mass");
  test.key("s");
  test.move_pointer(200,240,mouse);
  test.pointer_button(true,mouse);
  test.move_pointer(300,240,mouse);
  test.pointer_button(false,mouse);
  test.wait([&](const auto &) { return count(springs)==1; },"Span did not join the masses");
  const auto spring=read(springs);
  Check(std::abs(std::bit_cast<double>(read(spring+offsetof(CSpring,rest_len)))-100.0)<2,
        "Span joined masses at the wrong length");
  test.snapshot("span-bridge");
  test.key("ctrl-a");
  test.wait_text("FileName:");
  test.key("esc");
  test.wait([&](const auto &cells) {
    return test.visible(cells).find("FileName:")==std::string::npos && bridge_ready(17,1);
  },"Span did not save and restore the bridge");
  test.key("ctrl-n");
  test.wait([&](const auto &) { return bridge_ready(15,0); },
            "Span New did not clear the bridge");
  test.key("ctrl-o");
  test.wait_text("Game.DATA");
  test.key("down");
  test.key("esc");
  test.wait([&](const auto &) { return bridge_ready(17,1); },"Span Open did not reload the bridge");
  const auto loaded=read(head);
  test.key("spc");
  test.wait([&](const auto &) { return !(read(loaded+offsetof(CMathODE,flags))&ODEF_PAUSED); },
            "Span did not start the simulation");
  test.key("spc");
  test.wait([&](const auto &) { return read(loaded+offsetof(CMathODE,flags))&ODEF_PAUSED; },
            "Span did not pause the simulation");
  test.key("shift-esc");
  test.wait([&](const auto &cells) {
    return read(head)==old_ode && read(draw)==old_draw && read(animate)==old_animate &&
           test.visible(cells).find("T:/Apps/Span>")!=std::string::npos;
  },"Span did not restore the terminal");
  test.cmd("I64 spansize;U8 *spanfile=FileRead(\"B:/Span/Game.DATA\",&spansize);");
  test.cmd(R"("    SPFILE %X %X %X\n",spanfile,&spansize,Fs;)");
  const auto [file,size,task]=test.addresses("SPFILE ");
  (void)task;
  // SpanNew.HC serializes the header and the record tails starting at flags.
  constexpr size_t mass_size=104-32+3*8+4, spring_size=80-48+7*8+2*4;
  constexpr size_t expected_size=16+17*mass_size+spring_size;
  Check(read(size)==expected_size && test.in_memory(file,expected_size),
        "Span saved the wrong packed record sizes");
  const auto data=CaptureCompilerMemory(test.vm,test.dir/"span-game.data",file,expected_size);
  Check(ReadLE(data,0,8)==0x3ff0000000000000ULL && ReadLE(data,8,4)==17 &&
        ReadLE(data,12,4)==1,"Span saved a different version or queue counts");
  uint64_t hash=14695981039346656037ULL;
  for (auto byte:data) hash=(hash^byte)*1099511628211ULL;
  Check(hash==0x4b2ea2cff184bec5ULL,"Span saved different bridge bytes than TempleOS");
  test.cmd("Free(spanfile);");
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<"Original Span created, saved and reopened a bridge, ran and paused its ODE, then restored the terminal\n";
}
