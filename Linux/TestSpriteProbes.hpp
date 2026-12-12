#pragma once

#include "TestBitmapEditor.hpp"
#include "TestMeshNative.hpp"
#include "TestSpriteCodec.hpp"
#include "TestSpriteNative.hpp"
#include "TestSpriteRecords.hpp"
#include "TestSpriteSidebar.hpp"
#include "TestSpriteTransform.hpp"

static bool RunSpriteProbes(std::string_view mode, CCharacterGraphicsTest &test)
{
  if (mode.starts_with("--bitmap-editor"))
    VerifyBitmapEditor(test);
  else if (mode.starts_with("--sprite-sidebar"))
    VerifySpriteSidebar(test);
  else if (mode.starts_with("--sprite-transform"))
    VerifySpriteTransform(test);
  else if (mode.starts_with("--mesh-native"))
    VerifyMeshNative(test);
  else if (mode.starts_with("--sprite-codec"))
    VerifySpriteCodec(test);
  else if (mode.starts_with("--sprite-native"))
    VerifySpriteNative(test);
  else if (mode.starts_with("--sprite-records"))
    VerifySpriteRecords(test);
  else
    return false;
  return true;
}
