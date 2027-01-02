#pragma once

static void VerifyMemoryReport(CCharacterGraphicsTest &test, unsigned cpus)
{
  auto &vm = test.vm;
  vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.upload(fs::absolute("Linux/Fixtures/MemRepNativeProbe.HC"), true, true,
              true);
  test.cmd("    MRRun;");
  constexpr size_t bytes = 64 * 4 * 8;
  const auto [values, entries, doc] =
      test.addresses("MRSIZE ", {bytes, 9 * 8, 65536}, 1600);
  const auto data =
      FileRead(CaptureGuestFile(vm, test.dir / "sizes.bin", values, bytes));
  const auto text =
      FileRead(CaptureGuestFile(vm, test.dir / "report.bin", doc, 65536));
  if (!test.reference) {
    const auto code = ReadPhysical<9>(vm, entries);
    const char *names[]{"TSSSize",     "PenBrushesSize", "ScrnZoomTablesSize",
                        "TaskStkSize", "TaskQueSize",    "BlkDevsSize",
                        "DrvsSize",    "MemRepTask",     "MemRep"};
    for (size_t i = 0; i < std::size(names); ++i)
      Check(code[i] == ReadBootExport(vm,"__unholyos_holyc." +
                                          std::string(names[i]) + "Guest"),
            (std::string("Unexpected entry for ") + names[i]).c_str());
  }
  uint64_t hash = 0;
  for (auto b : data)
    hash = hash * 31 + b;
  std::cout << "MemRep sizes " << std::hex << hash << std::dec << std::endl;
  const size_t header=test.reference ? 16 : sizeof(CMemUsed);
  auto alloc=[&](size_t size) { return BootAllocationSize(size,header); };
  for (size_t i=0;i<64;i++) {
    const auto stack=(i&2) ? alloc(sizeof(CTaskStk)+i*9)+
                            ((i&1) ? alloc(sizeof(CTaskStk)+i*19) : 0) : 0;
    const auto tss=alloc(sizeof(CTSS))+alloc(1+i*3)+alloc(1+i*5)+
                   ((i&4) ? alloc(1+i*7) : 0);
    const auto waiting=(i&8) ? alloc(sizeof(CJob))+((i&32) ? alloc(i+1) : 0) : 0;
    const auto done=(i&16) ? alloc(sizeof(CJob))+alloc(i*7+1) : 0;
    Check(ReadLE(data,i*32,8)==stack && ReadLE(data,i*32+8,8)==tss &&
          ReadLE(data,i*32+16,8)==waiting+done,
          ("Wrong task stack, TSS or job queue size in row "+std::to_string(i)).c_str());
    Check(ReadLE(data,i*32+24,8)==1,
          "MemRep changed the queue lock, interrupts or task validation");
  }
  if (header==16)
    Check(hash==0x75ec184e07334ecbULL,"Task memory report differs from TempleOS");
  const std::string_view report(reinterpret_cast<const char *>(text.data()),
                                text.size());
  for (auto label :
       {"$FG,0$Low Memory\t:0000100000$FG$\n", "High Memory",
        "$LK,\"SYS_FIXED_AREA\",A=\"MN:CSysFixedArea\"$"
        "\t:0000100000-0000101FFF\n",
        "HeapCtrls", "TSSes", "HashTable", "AutoComplete",
        "RAMDsk B\t:000000F400/0004000200\n", "BlkDevs\t:0000000DE8\n",
        "CmpCtrl", "gr.win_z_buf\t:00000047D0\n"})
    Check(report.find(label) != report.npos,
          (std::string("MemRep omitted ") + label).c_str());
  auto amount=[&](std::string_view name,uint64_t bytes) {
    std::ostringstream line;
    line<<name<<':'<<std::uppercase<<std::hex<<std::setfill('0')<<std::setw(10)<<bytes<<'\n';
    Check(report.find(line.str())!=report.npos,("MemRep omitted "+line.str()).c_str());
  };
  // DCSize counts the header and pixels, excluding the transform matrix.
  uint64_t brushes=0,zoom=0;
  for (size_t i=0;i<GR_PEN_BRUSHES_NUM;i++)
    brushes+=4*(alloc(408)+alloc(((i+7)&~size_t{7})*i));
  for (unsigned i=1;i<=GR_SCRN_ZOOM_MAX;i++)
    zoom+=alloc(256*i);
  amount("gr.pen_brushes\t",brushes);
  amount("gr.scrn_zoom_tbles\t",zoom);
  amount("gr.zoomed_dc\t",alloc(408)+alloc(GR_WIDTH*GR_HEIGHT));
  amount("FPU\t\t",alloc(sizeof(CFPU)+15+8));
  amount("Drvs\t",0x1608+2*(header-16));
  amount("DskCache\t",0x4020810+header-16);
  amount("CMathODE\t",0x4E0+3*(header-16));
  amount("TSSes\t",cpus*(alloc(sizeof(CTSS))+3*alloc(MEM_INTERRUPT_STK)));
  for (unsigned i = 0; i < cpus; i++)
    Check(report.find("$FG,5$CPU" + std::to_string(i) + "$FG$\n") !=
              report.npos,
          "MemRep omitted a CPU");
  test.cmd("DefineLoad(\"DISK_TRACE_MEM\",\"1\");");
  test.upload(fs::absolute("Linux/Fixtures/DiskCallers.HC"),true,true,true);
  test.wait_text("Disk callers F F 1 0 41 BB320CA0FC2A5C7E DONE",450);
  test.upload(fs::absolute("Linux/Fixtures/MemoryFrames.HC"),true,true,true);
  test.wait_text("Memory frames FF DONE",450);
  test.wait_text("Hash buckets 3F DONE",450);
  test.wait_text("Report validation 3F DONE",450);
  test.cmd("6*7;");
  test.wait_text("ans=0x0000002A=42");
}
