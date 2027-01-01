#include "TestProbeCatalog.hpp"

#include <algorithm>
#include <array>
#include <string>

// Keep each group with its expected strings and exception lists.
namespace Expected
{
#include "TestCompilerOutput.hpp"
}

std::span<const CTextProbe> StorageServiceProbes(std::string_view mode)
{
  return Expected::StorageServiceProbes(mode);
}

#define TEST_PROBE(name) constinit const CTextProbe &name=Expected::name;
#define TEST_GROUP(name) constinit const std::span<const CTextProbe> name=Expected::name;
#include "TestProbeDefinitions.inc"
#undef TEST_GROUP
#undef TEST_PROBE
