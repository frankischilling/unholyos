#pragma once

#include "../Kernel/Compress.UHPP"

static Bytes DistroArchiveRead(const Bytes &disc, uint64_t directory,
                               const std::string &name,
                               std::span<const uint8_t> original = {})
{
  const auto entry = FindRedSeaEntry(disc, directory, name);
  const auto start = ReadLE(disc, entry + 40, 8);
  const auto size = ReadLE(disc, entry + 48, 8);
  Check(start < disc.size() / BLK_SIZE &&
            size <= disc.size() - start * BLK_SIZE,
        "Invalid compressed file on the guest DVD");
  const auto *src = disc.data() + start * BLK_SIZE;
  if (!original.empty() &&
      (original.size() != size || !std::equal(original.begin(), original.end(), src)))
    throw std::runtime_error("DVD archive differs from the original " + name);
  CArcCompress header{};
  Check(ArcReadHeader(src, size, header) && header.compressed_size == size &&
            header.expanded_size && header.expanded_size <= disc.size(),
        "Invalid guest archive header");
  Bytes data(header.expanded_size);
  CArcDecodeCtrl ctrl{};
  Check(ArcExpandBuf(src, size, data.data(), data.size(), &ctrl),
        "Cannot expand the guest archive");
  return data;
}

static Bytes DistroMapRead(const Bytes &disc, const std::string &project)
{
  const auto root = ReadLE(disc, 88 * BLK_SIZE + 24, 8);
  const auto dir = FindRedSeaEntry(disc, root, project);
  return DistroArchiveRead(disc, ReadLE(disc, dir + 40, 8), project + ".MAP.Z");
}

struct CDistroMap
{
  std::string links;
  std::vector<std::pair<uint32_t, uint32_t>> ranges;

  explicit CDistroMap(const Bytes &data)
  {
    const auto end = std::find(data.begin(), data.end(), 0);
    Check(end != data.end() && end != data.begin(), "Missing source map links");
    links.assign(data.begin(), end);
    size_t bins = 0;
    for (size_t pos = 0; pos < links.size();) {
      const auto nl = links.find('\n', pos);
      Check(nl != links.npos, "Unterminated source map row");
      const auto row = std::string_view(links).substr(pos, nl - pos);
      Check(row.starts_with("$LK,\"") && row.ends_with('$'),
            "Invalid map link");
      if (const auto bi = row.rfind(",BI="); bi != row.npos)
        Check(row.substr(bi + 4) == std::to_string(++bins) + "$",
              "Out of sequence debug table reference");
      pos = nl + 1;
    }

    // MapFileWrite stores one CDbgInfo per BI link. Addresses depend on the
    // generated code. Compare each function's line bounds and table size.
    for (size_t pos = links.size() + 1; pos < data.size();) {
      const auto id = ReadLE(data, pos, 8);
      const auto len = ReadLE(data, pos + 8, 4);
      const auto uses = ReadLE(data, pos + 12, 4);
      pos += 16;
      Check(id == ranges.size() + 1 && uses == 1 && len >= 8 &&
                len <= data.size() - pos,
            "Invalid map binary record");
      const auto lo = ReadLE(data, pos, 4);
      const auto hi = ReadLE(data, pos + 4, 4);
      Check(hi >= lo && len == 8 + 4 * (hi + 2 - lo),
            "Invalid CDbgInfo line span");
      ranges.emplace_back(lo, hi);
      pos += len;
    }
    Check(bins && bins == ranges.size(), "Missing source map debug tables");
  }
};

static void VerifyDistroMaps(const Bytes &stock, const Bytes &native)
{
  for (const std::string project : {"Compiler", "Kernel"}) {
    const CDistroMap expected(DistroMapRead(stock, project));
    const CDistroMap actual(DistroMapRead(native, project));
    if (expected.links != actual.links) {
      const auto mismatch =
          std::mismatch(expected.links.begin(), expected.links.end(),
                        actual.links.begin(), actual.links.end());
      const auto line =
          1 + std::count(expected.links.begin(), mismatch.first, '\n');
      throw std::runtime_error(project + " map differs at link " +
                               std::to_string(line));
    }
    if (expected.ranges != actual.ranges) {
      const auto mismatch =
          std::mismatch(expected.ranges.begin(), expected.ranges.end(),
                        actual.ranges.begin(), actual.ranges.end());
      const auto id = 1 + (mismatch.first - expected.ranges.begin());
      throw std::runtime_error(
          project + " debug lines differ at BI=" + std::to_string(id));
    }
    std::cout << project << " matched "
              << std::count(actual.links.begin(), actual.links.end(), '\n')
              << " ordered source links and " << actual.ranges.size()
              << " function line ranges\n";
  }
}
