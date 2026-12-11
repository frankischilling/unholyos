#pragma once

#include "BootMedia.hpp"
#include <functional>
#include <optional>

namespace Tosz {
constexpr size_t Width=640,Height=480,SampleRate=8000;
constexpr int64_t FrameTicks=49710*1001/30000;

Bytes Expand(std::span<const uint8_t> packed,bool ascii=false);
Bytes Bitmap(std::span<const uint8_t> pixels);
// Each numbered MV starts with a fresh canvas, while its frame clock continues.
size_t MovieFrames(std::span<const uint8_t> movie,std::optional<int64_t> &clock,
                   const std::function<void(std::span<const uint8_t>)> &frame);
void AudioSegments(std::span<const uint8_t> events,
                   const std::function<void(std::span<const uint8_t>)> &segment);
std::string NumberedName(std::string_view pattern,size_t index);
}

int ToszMain(int argc,char **argv,bool recorded_audio);
