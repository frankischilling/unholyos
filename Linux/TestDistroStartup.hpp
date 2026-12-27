#pragma once

static void WaitDistroDesktop(CCharacterGraphicsTest &test,const char *prompt,
                             bool optional_tour=false)
{
  if (test.reference) {
    test.WaitDesktop(prompt,false,optional_tour);
    return;
  }
  Check(test.boot.find("UnholyOS: PS/2 heap FIFOs") == std::string::npos &&
            test.boot.find("UnholyOS: text base") == std::string::npos,
        "Distribution kernel ran fixture instrumentation");
  test.base = ReadPhysical<1>(
      test.vm, ReadBootExport(test.vm,"gr") + offsetof(CGrGlbls, text_base))[0];
  Check(test.in_memory(test.base, sizeof(CCharacterGraphicsTest::Cells)),
        "Invalid distribution graphics text layer");
  test.wait_text(prompt);
}

// The instrumented and account fixtures have their own startup jobs. Read
// just the RedSea root so a renamed distribution still gets the DVD prompts.
static bool DistroOnce(const fs::path &media)
{
  std::ifstream file(media,std::ios::binary|std::ios::ate);
  file.exceptions(std::ios::badbit|std::ios::failbit);
  const uint64_t bytes=file.tellg();
  auto read=[&](uint64_t pos,Bytes &buf) {
    file.seekg(pos);
    file.read(reinterpret_cast<char *>(buf.data()),buf.size());
  };
  Bytes sector(512);
  read(88*512,sector);
  const auto root=ReadLE(sector,24,8);
  Check(root>=89 && root<bytes/512,"Unexpected DVD root");
  read(root*512,sector);
  const auto size=ReadLE(sector,48,8);
  Check(size>=512 && size%512==0 && size<=bytes-root*512,"Invalid DVD root extent");
  Bytes entries(size);
  read(root*512,entries);
  return FindRedSeaEntryOrZero(entries,0,"Once.HC.Z");
}

static void AnswerDistroOnce(CCharacterGraphicsTest &test,bool hard_drive,bool capture)
{
  if (!hard_drive) {
    test.wait_text("Install onto hard drive (y or n)?");
    if (capture) test.snapshot("install-prompt");
    test.key("n");
  }
  test.wait_text("Take Tour(y or n)?");
  if (capture) test.snapshot("tour-prompt");
  test.key("n");
  const auto text=test.visible(test.wait_text("Take Tour(y or n)? NO"));
  if (capture) {
    std::ofstream(test.dir/"once.txt")<<text;
    Check(text.find(hard_drive ? "Tip of the Day" : "Install onto hard drive (y or n)? NO")!=
          text.npos,"Once did not show the boot source prompts");
  }
}

static void DistroStartup(CCharacterGraphicsTest &test,const fs::path &media,
                          std::string_view mode,bool hard_drive,bool capture)
{
  WaitDistroDesktop(test,hard_drive && !test.reference ? "D:/Home>" : "T:/Home>",
                    mode=="--account-home-reference");
  if (test.reference || mode=="--original-startup-hd")
    return;
  if (hard_drive || DistroOnce(media))
    AnswerDistroOnce(test,hard_drive,capture);
  else
    Check(!capture,"Missing Once.HC.Z on the live DVD");
}
