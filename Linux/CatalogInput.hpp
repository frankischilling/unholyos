#pragma once

#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <regex>
#include <string>
#include <string_view>

static void CatalogSource(const std::string &source)
{
  Check(std::regex_match(source,std::regex(
      R"((Demo/(Games/(Stadium/)?|Graphics/|Lectures/)|Apps/[A-Za-z-]+/)[A-Za-z0-9-]+\.HC)")) &&
      fs::is_regular_file(source),"Invalid catalog source");
}

static void CatalogCheckScreen(std::string_view screen)
{
  Check(screen.find("Exception in WinMgr")==screen.npos &&
        screen.find("Compiler Error")==screen.npos &&
        screen.find("ERR:")==screen.npos && screen.find("Unhandled Exception")==screen.npos &&
        screen.find("File not found")==screen.npos,"Guest reported an error");
}

template<class Image>
static size_t CatalogDelta(const Image &first,const Image &last)
{
  // Ignore the clock and the terminal border.
  size_t changed=0;
  for (size_t y=16;y<464;y++)
    for (size_t x=16;x<624;x++) {
      const auto p=(640*y+x)*3;
      changed+=first[p]!=last[p] || first[p+1]!=last[p+1] || first[p+2]!=last[p+2];
    }
  return changed;
}

// A long document can scroll its include command off the top. Only the
// terminal body has an idle prompt. The title and status can contain paths.
static bool CatalogPrompt(std::string_view screen)
{
  constexpr std::string_view prompt="T:/Home>";
  constexpr size_t stride=81;
  if (screen.size()<3*stride)
    return false;
  const auto pos=screen.rfind(prompt,screen.size()-stride-1);
  return pos!=screen.npos && pos>=2*stride && pos%stride==1 &&
         screen.find_first_not_of(' ',pos+prompt.size())==screen.find('\n',pos);
}

static unsigned CatalogSeconds()
{
  unsigned seconds=3;
  if (const auto *setting=std::getenv("CATALOG_SECONDS")) {
    const std::string_view value(setting);
    const auto end=setting+value.size();
    const auto result=std::from_chars(setting,end,seconds);
    Check(result.ec==std::errc{} && result.ptr==end && seconds,
          "CATALOG_SECONDS must be a positive whole number");
  }
  return seconds;
}

static bool CatalogMouse(std::string_view file)
{
  return file=="Apps/X-Caliber/Run" || file=="Apps/GrModels/Run" ||
         file=="Apps/ToTheFront/Run";
}

static bool CatalogWaitForDraw(std::string_view file)
{
  return file=="Apps/X-Caliber/Run" || file=="Apps/ToTheFront/Run" ||
         file=="Demo/Games/Talons";
}

// Start the same original programs and dismiss the same dialogs on each VM.
template<class K,class C,class W,class T>
static void CatalogInput(std::string_view file,K key,C click,W wait,T type)
{
  if (file=="Apps/ToTheFront/Run") {
    wait("GameSeed(0x");
    type("12345");
    key("ret");
    for (int player=1;player<=2;player++) {
      wait("Player "+std::to_string(player)+" Type");
      click("Human");
    }
    wait("to move or fire units.");
    click("OKAY");
  } else if (file=="Apps/GrModels/Run") {
    wait("Make a CSprite model");
    click("Ball");
    wait("Longitude Faces");
    key("esc");
    wait("Single-Sided");
    click("BLUE");
    wait("Vertices:");
  } else if (file=="Apps/X-Caliber/Run") {
    wait("Face away from Sun in solar storm.");
    click("OKAY");
  }
  if (file=="Demo/Games/TreeCheckers" || file=="Demo/Games/RocketScience")
    key("spc");
  if (file=="Demo/Graphics/LightTable")
    key("ret");
  if (!CatalogMouse(file)) {
    // Large games can still be compiling when the first frame appears.
    // Require a visible button before acknowledging an instruction page.
    const int pages=file=="Demo/Games/Wenceslas" ? 3 : file=="Demo/Games/BigGuns" ? 2 :
        (file=="Demo/Games/BattleLines" || file=="Demo/Games/FlapBat" ||
         file=="Demo/Games/FlatTops" || file=="Demo/Games/MassSpring" ||
         file=="Demo/Games/RawHide" || file=="Demo/Games/TreeCheckers" ||
         file=="Demo/Games/ZoneOut" || file=="Apps/KeepAway/Run" ||
         file=="Apps/Span/Run" || file=="Demo/Graphics/PoleZeros" ||
         file=="Demo/Graphics/PredatorPrey");
    for (int i=0;i<pages;i++) {
      wait("OKAY");
      key("spc");
    }
  }
  if (file=="Apps/Titanium/Run" || file=="Apps/Strut/Run" ||
      file=="Demo/Games/Digits" || file=="Demo/Games/Rocket" ||
      file=="Demo/Games/RocketScience")
    key("spc");
}
