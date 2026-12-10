#pragma once

#include "../Adam/AMathODE.hpp"
#include "../Adam/Ctrls/CtrlsBttn.hpp"
#include <cmath>

// Read short original HolyC global names from the task's own hash table.
static uint64_t SpriteGameGlobal(CCharacterGraphicsTest &test,uint64_t task,
                                 std::string_view name)
{
  Check(name.size()<16,"Sprite game symbol name is too long");
  uint64_t hash=0;
  for (unsigned char ch:name)
    hash=2*hash+ch;
  hash+=(hash>>16)+((hash>>15)&1);
  const auto table=ReadPhysical<1>(test.vm,task+offsetof(CTask,hash_table))[0];
  Check(test.in_memory(table,sizeof(CHashTable)),"Missing game hash table");
  const auto fields=ReadPhysical<4>(test.vm,table);
  Check(fields[1]<65536 && test.in_memory(fields[3],(fields[1]+1)*8),
        "Invalid game hash table");
  auto p=ReadPhysical<1>(test.vm,fields[3]+(hash&fields[1])*8)[0];
  for (unsigned n=0;p && n<128;n++) {
    Check(test.in_memory(p,sizeof(CHash)),"Invalid game symbol");
    const auto entry=ReadPhysical<3>(test.vm,p);
    if ((entry[2]&HTT_GLBL_VAR) && ReadGuestName(test.vm,entry[1])==name) {
      const auto addr=ReadPhysical<1>(test.vm,p+offsetof(CHashGlblVar,data_addr))[0];
      Check(test.in_memory(addr,1),"Invalid game global");
      return addr;
    }
    p=entry[0];
  }
  throw std::runtime_error("Missing game global "+std::string(name));
}

static void VerifySpriteGame(CCharacterGraphicsTest &test,std::string_view mode)
{
  test.vm.ResetDeadline(160s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);Seed(12345);");
  test.cmd(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("MOUSE ",{16,1,1});
  test.cmd(R"("GAME %X %X %X\n",Fs,&winmgr.updates,gr.dc;)");
  const auto [task,updates,dc]=test.addresses("GAME ");
  const auto read=[&](uint64_t addr) { return ReadPhysical<1>(test.vm,addr)[0]; };
  const auto animate=task+offsetof(CTask,animate_task);
  const auto draw=task+offsetof(CTask,draw_it);
  const auto settings=task+offsetof(CTask,next_settings);
  const auto menu=task+offsetof(CTask,cur_menu);
  const auto ctrl=task+offsetof(CTask,next_ctrl);
  const auto last_ctrl=task+offsetof(CTask,last_ctrl);
  const auto ode_head=task+offsetof(CTask,next_ode);
  const auto old_animate=read(animate),old_draw=read(draw),old_settings=read(settings),
             old_menu=read(menu),old_ctrl=read(ctrl),old_last_ctrl=read(last_ctrl),
             old_ode=read(ode_head);
  const bool strut=mode.starts_with("--strut"),zing=mode.starts_with("--zing");
  const std::string path=strut ? "T:/Apps/Strut/Run.HC" :
      zing ? "T:/Demo/Games/Zing.HC" : "T:/Demo/Games/ElephantWalk.HC";
  const auto first=read(updates);
  test.cmd("ExeFile(\""+path+(test.reference ? ".Z" : "")+"\");");
  if (strut) {
    test.wait_text("Build a ship.");
    std::this_thread::sleep_for(350ms);
    test.key("spc");
    test.wait([&](const auto &) {
      return read(draw)!=old_draw && read(ode_head)!=old_ode &&
             read(last_ctrl)!=old_last_ctrl;
    },"Strut did not start its editor",400);
    const auto ode=read(ode_head);
    const auto mass=ode+offsetof(CMathODE,next_mass);
    const auto spring=ode+offsetof(CMathODE,next_spring);
    const auto count=[&](uint64_t head) {
      unsigned n=0;
      for (auto p=read(head);p!=head;p=read(p)) {
        Check(test.in_memory(p,16) && n<16,"Invalid Strut queue");
        n++;
      }
      return n;
    };
    Check(!count(mass) && !count(spring),"Strut did not start with an empty ship");
    test.key("m");
    test.click_pixel(220,240,mouse);
    test.wait([&](const auto &) {return count(mass)==1;},"Strut did not place the first mass");
    const auto a=read(mass);
    const auto position=[&](uint64_t p) {
      const auto v=ReadPhysical<2>(test.vm,p+offsetof(CMass,saved_state));
      const auto box=ReadPhysical<8>(test.vm,task+offsetof(CTask,pix_left));
      return std::array<int64_t,2>{
          int64_t(std::bit_cast<double>(v[0]))+int64_t(box[0])+int64_t(box[6]),
          int64_t(std::bit_cast<double>(v[1]))+int64_t(box[3])+int64_t(box[7])};
    };
    // The original draw callback centers the first mass on every frame.
    std::this_thread::sleep_for(350ms);
    const auto origin=position(a);
    Check(origin[0]>100 && origin[0]<450 && origin[1]>100 && origin[1]<400,
          "Strut did not center the first mass");
    test.click_pixel(origin[0]+120,origin[1],mouse);
    test.wait([&](const auto &) {return count(mass)==2;},"Strut did not place the second mass");
    const auto b=read(a);
    test.key("s");
    const auto pa=position(a),pb=position(b);
    test.move_pointer(pa[0],pa[1],mouse);
    test.pointer_button(true,mouse);
    test.move_pointer(pb[0],pb[1],mouse);
    test.pointer_button(false,mouse);
    test.wait([&](const auto &) {return count(spring)==1;},"Strut did not join its masses");
    const auto s=read(spring);
    Check(read(s+offsetof(CSpring,end1))==a && read(s+offsetof(CSpring,end2))==b,
          "Strut joined the wrong masses");
    const auto rest=std::bit_cast<double>(read(s+offsetof(CSpring,rest_len)));
    Check(rest>=118 && rest<=122,"Strut spring length differs from mouse placement");
    test.key("spc");
    test.wait([&](const auto &) {return !(read(ode+offsetof(CMathODE,flags))&ODEF_PAUSED);},
              "Strut did not enter play mode");
    test.snapshot("strut-play");
    test.key("spc");
    test.wait([&](const auto &) {return read(ode+offsetof(CMathODE,flags))&ODEF_PAUSED;},
              "Strut did not return to edit mode");
  } else if (zing) {
    test.wait([&](const auto &) {return read(draw)!=old_draw && read(animate)!=old_animate;},
              "Zing did not start its animation",400);
    const auto head=SpriteGameGlobal(test,task,"head");
    const auto bow=SpriteGameGlobal(test,task,"bow_drawn");
    const auto box=ReadPhysical<8>(test.vm,task+offsetof(CTask,pix_left));
    const int64_t x=box[0]+box[2]/2+box[6],y=box[3]+13*box[5]/16+box[7];
    Check(read(head)==head,"Zing arrow queue did not start empty");
    test.move_pointer(x,y,mouse);
    test.pointer_button(true,mouse);
    test.wait([&](const auto &) {return ReadPhysical<1>(test.vm,bow,'b')[0]!=0;},
              "Zing did not draw its bow");
    test.move_pointer(x-16,y,mouse);
    test.pointer_button(false,mouse);
    test.wait([&](const auto &) {return read(head)!=head;},"Zing did not release an arrow");
    const auto arrow=read(head);
    const auto state=ReadPhysical<6>(test.vm,arrow);
    const auto pos=std::bit_cast<double>(state[2]);
    Check(std::bit_cast<double>(state[4])>120 &&
          std::abs(std::bit_cast<double>(state[5]))<30,
          "Zing arrow velocity differs from the drag");
    test.wait([&](const auto &) {
      return read(head)==arrow && std::bit_cast<double>(read(arrow+16))>pos+5;
    },"Zing arrow did not move");
    test.snapshot("zing-arrow");
    test.key("ret");
    test.wait([&](const auto &) {return read(head)==head;},"Zing restart did not clear arrows");
  } else {
    const auto body=read(dc+offsetof(CDC,body));
    Check(test.in_memory(body,GR_WIDTH*GR_HEIGHT),"Missing desktop bitmap");
    const auto bounds=[&]() {
      const auto pixels=CaptureCompilerMemory(test.vm,test.dir/"elephant-body.bin",
                                               body,GR_WIDTH*GR_HEIGHT);
      std::array<int,4> b{640,480,-1,-1};
      for (int y=0;y<480;y++)
        for (int x=0;x<640;x++)
          if (pixels[y*640+x]!=TRANSPARENT) {
            b[0]=std::min(b[0],x); b[1]=std::min(b[1],y);
            b[2]=std::max(b[2],x); b[3]=std::max(b[3],y);
          }
      return b;
    };
    std::array<int,4> initial{};
    test.wait([&](const auto &) {
      initial=bounds();
      return initial[2]-initial[0]>30 && initial[3]-initial[1]>30;
    },"ElephantWalk did not render its sprite",80);
    test.key("down");
    test.wait([&](const auto &) {
      const auto b=bounds();
      return b[3]>initial[3]+16 && b[1]>initial[1]+16;
    },"ElephantWalk did not move its sprite down",80);
    test.key("right");
    test.snapshot("elephant-walk");
  }
  Check(read(updates)>first,"Sprite game stopped updating");
  test.key("esc");
  test.wait([&](const auto &cells) {
    return read(animate)==old_animate && read(draw)==old_draw &&
           read(settings)==old_settings && read(menu)==old_menu &&
           read(ctrl)==old_ctrl && read(last_ctrl)==old_last_ctrl && read(ode_head)==old_ode &&
           test.visible(cells).find(strut ? "T:/Apps/Strut>" : "T:/Home>")!=std::string::npos;
  },"Sprite game did not restore its task state",400);
  test.cmd("6*7;");
  test.wait_text("=42");
  std::cout<<(strut ? "Strut built a spring and switched edit/play modes" :
              zing ? "Zing launched and cleared a moving arrow" :
                     "ElephantWalk rendered and moved its embedded sprite")
           <<" and returned to the original task\n";
}
