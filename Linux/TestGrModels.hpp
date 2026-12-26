#pragma once

static void VerifyGrModels(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(120s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd(R"("MOUSE %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse = test.addresses("MOUSE ", {16, 1, 1});
  test.cmd("CDocBin *gbin;");
  test.cmd(R"(ExeFile("T:/Apps/GrModels/Run.HC");)");
  test.wait_text("Make a CSprite model");
  auto click = [&](std::string_view name) {
    // DocMenu can move a button as it lays out the form. Check its
    // position after moving the mouse, before sending a button event.
    for (unsigned attempt=0;attempt<5;attempt++) {
      const auto index=test.visible(test.wait_text(name)).find(name);
      Check(index<81*60 && index%81+name.size()<=80,"Missing GrModels button");
      const auto center=index+name.size()/2;
      test.move_pointer((center%81)*8+4,(center/81)*8+4,mouse);
      if (test.visible(test.capture()).compare(index,name.size(),name)==0) {
        test.pointer_button(true,mouse);
        test.pointer_button(false,mouse);
        return;
      }
    }
    throw std::runtime_error("Moving GrModels button "+std::string(name));
  };
  click("Ball");
  test.wait_text("Longitude Faces");
  test.key("esc");
  test.wait_text("Single-Sided");
  click("BLUE");
  test.wait_text("Vertices:");
  auto capture = [&](const char *name) {
    test.wait_text("Do another");
    test.snapshot(name);
    test.key("n");
    test.wait_text("T:/Apps/GrModels>");
    test.cmd("gbin=(DocPut)->bin_head.last;");
    test.cmd(std::string("\"") + name +
             R"( %X %X %X\n",gbin,gbin->data,&gbin->size;)");
    const auto bin = test.addresses(std::string(name) + " ");
    const auto size = ReadPhysical<1>(test.vm, bin[2], 'w')[0];
    Check(size >= 10 && size < 65536 && test.in_memory(bin[1], size),
          "Invalid GrModels sprite size");
    const auto mesh = CaptureCompilerMemory(
        test.vm, test.dir / (std::string(name) + ".bin"), bin[1], size);
    uint64_t hash = 14695981039346656037ULL;
    for (auto byte : mesh)
      hash = (hash ^ byte) * 1099511628211ULL;
    std::cout << name << " vertices " << ReadLE(mesh, 1, 4) << " triangles "
              << ReadLE(mesh, 5, 4) << " bytes " << mesh.size() << " hash "
              << std::hex << hash << std::dec << '\n';
    return hash;
  };
  // BallGen uses trigonometry when it quantizes vertex coordinates.
  // Compare with the stock mesh on the same QEMU accelerator.
  const auto *accel=std::getenv("FRAME_ACCEL");
  const bool kvm=accel && std::string_view(accel)=="kvm";
  Check(capture("Ball") == (kvm ? 0x40d5250a76d4f521ULL : 0x3c7d782b6a51b090ULL),
        "GrModels ball mesh differs from the reference DVD");
  test.cmd(R"(DocClear(,1);"Next %s\n","model";)");
  test.wait_text("Next model");
  test.cmd("Models;");
  test.wait_text("Make a CSprite model");
  click("Man");
  test.wait_text("Torso Length");
  test.key("esc");
  for (const auto &[part, color] :
       std::array<std::pair<const char *, const char *>, 4>{
           {{"Shirt", "__BLUE"},
            {"Pants", "__GREEN"},
            {"Skin", "__BROWN"},
            {"Shoes", "__RED"}}}) {
    test.wait_text(part);
    click(color);
  }
  Check(capture("Man") == 0x4eccba622690c8ecULL,
        "GrModels man mesh differs from the reference DVD");
}
