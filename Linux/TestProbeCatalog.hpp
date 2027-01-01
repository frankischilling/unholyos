#pragma once

#include <cstddef>
#include <span>
#include <string_view>

struct CTextProbe
{
  const char *name, *source, *module;
  std::string_view first, finish, expected;
  std::span<const std::string_view> exceptions{};
  bool allow_prefix=false;
  const char *reference_file=nullptr;
  bool native_only=false;
  std::string_view module_expected{};
};

inline constexpr std::string_view compiler_exception[]{"Compiler"};
inline constexpr std::string_view four_compiler_exceptions[]{"Compiler","Compiler","Compiler","Compiler"};
inline constexpr std::string_view undefined_extern_exception[]{"UndefExt"};
inline constexpr std::size_t fat_sector_native_count=1;

std::span<const CTextProbe> StorageServiceProbes(std::string_view mode);

#define TEST_PROBE(name) extern const CTextProbe &name;
#define TEST_GROUP(name) extern const std::span<const CTextProbe> name;
#include "TestProbeDefinitions.inc"
#undef TEST_GROUP
#undef TEST_PROBE
