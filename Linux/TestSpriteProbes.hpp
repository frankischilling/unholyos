#pragma once

#include "TestBitmapEditor.hpp"
#include "TestMeshNative.hpp"
#include "TestSpriteCodec.hpp"
#include "TestSpriteControl.hpp"
#include "TestSpriteMain.hpp"
#include "TestSpriteNative.hpp"
#include "TestSpriteRecords.hpp"
#include "TestSpriteSidebar.hpp"
#include "TestSpriteTransform.hpp"

using CSpriteProbe = void (*)(CCharacterGraphicsTest &);

static CSpriteProbe SpriteProbe(std::string_view mode)
{
  constexpr std::string_view suffix = "-reference";
  if (mode.ends_with(suffix))
    mode.remove_suffix(suffix.size());
  static constexpr std::pair<std::string_view, CSpriteProbe> probes[]{
      {"--bitmap-editor", VerifyBitmapEditor},
      {"--sprite-sidebar", VerifySpriteSidebar},
      {"--sprite-transform", VerifySpriteTransform},
      {"--sprite-control", VerifySpriteControl},
      {"--sprite-main", VerifySpriteMain},
      {"--mesh-native", VerifyMeshNative},
      {"--sprite-codec", VerifySpriteCodec},
      {"--sprite-native", VerifySpriteNative},
      {"--sprite-records", VerifySpriteRecords},
  };
  for (auto [option, probe] : probes)
    if (option == mode)
      return probe;
  return nullptr;
}
