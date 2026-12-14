#include "TOSZ.hpp"
#include "../Kernel/Compress.UHPP"

#include <algorithm>
#include <array>
#include <bit>
#include <limits>

namespace Tosz {
constexpr size_t ArchiveLimit=0x20000000;

static void Require(bool okay,const char *message)
{
  if (!okay) throw std::runtime_error(message);
}

Bytes Expand(std::span<const uint8_t> packed,bool ascii)
{
  CArcCompress arc{};
  Require(ArcReadHeader(packed.data(),packed.size(),arc) &&
          arc.compressed_size==packed.size() && arc.expanded_size<ArchiveLimit,
          "Invalid TempleOS archive header");
  Bytes output(arc.expanded_size);
  CArcDecodeCtrl ctrl{};
  Require(ArcExpandBuf(packed.data(),packed.size(),output.data(),output.size(),&ctrl),
          "Invalid TempleOS archive payload");
  if (ascii) {
    output.erase(std::remove(output.begin(),output.end(),5),output.end());
    std::replace(output.begin(),output.end(),31,32);
  }
  return output;
}

static void PutLE(Bytes &bytes,size_t pos,uint64_t value,size_t count)
{
  for (size_t i=0;i<count;i++) bytes.at(pos+i)=value>>(8*i);
}

Bytes Bitmap(std::span<const uint8_t> pixels)
{
  Require(pixels.size()==Width*Height,"Wrong movie canvas size");
  constexpr size_t header=118;
  Bytes out(header);
  out[0]='B'; out[1]='M';
  PutLE(out,10,header,4); PutLE(out,14,40,4);
  PutLE(out,18,Width,4); PutLE(out,22,Height,4);
  PutLE(out,26,1,2); PutLE(out,28,4,2); PutLE(out,30,2,4);
  constexpr std::array<std::array<uint8_t,3>,16> palette{{
      {0,0,0},{170,0,0},{0,170,0},{170,170,0},{0,0,170},{170,0,170},
      {0,85,170},{170,170,170},{85,85,85},{255,85,85},{85,255,85},
      {255,255,85},{85,85,255},{255,85,255},{85,255,255},{255,255,255}}};
  for (size_t i=0;i<palette.size();i++)
    std::copy(palette[i].begin(),palette[i].end(),out.begin()+54+i*4);
  // BMPRLE4To uses the standard palette, even if an MV record carries one.
  for (size_t y=Height;y--;) {
    for (size_t x=0;x<Width;) {
      const auto p=y*Width+x;
      const uint8_t a=pixels[p]&15,b=p+1<pixels.size()?pixels[p+1]&15:0;
      size_t n=std::min<size_t>(2,Width-x);
      if (n==2 && a==b)
        while (x+n<Width && n<255 && (pixels[p+n]&15)==a) n++;
      out.push_back(n);
      out.push_back((a<<4)|b);
      x+=n;
    }
    out.push_back(0); out.push_back(0);
  }
  PutLE(out,2,out.size(),4); PutLE(out,34,out.size()-header,4);
  return out;
}

static int32_t I32(std::span<const uint8_t> bytes,size_t offset)
{
  return std::bit_cast<int32_t>(uint32_t(ReadLE(bytes,offset,4)));
}

size_t MovieFrames(std::span<const uint8_t> movie,std::optional<int64_t> &clock,
                   const std::function<void(std::span<const uint8_t>)> &frame)
{
  Bytes canvas(Width*Height);
  size_t count=0;
  while (!movie.empty()) {
    Require(movie.size()>=32,"Truncated MV header");
    const auto ticks=std::bit_cast<int64_t>(ReadLE(movie,0,8));
    const int64_t x=I32(movie,8),y=I32(movie,12),width=I32(movie,16),
                  pitch=I32(movie,20),height=I32(movie,24);
    const auto flags=ReadLE(movie,28,4);
    Require(width>0 && height>0 && pitch>=width && !(pitch&7) &&
            uint64_t(pitch)*height<ArchiveLimit && !(flags&~3ULL),"Invalid MV dimensions or flags");
    const size_t head=32+((flags&2)?128:0);
    Require(movie.size()>=head,"Truncated MV palette");
    movie=movie.subspan(head);
    const auto bytes=static_cast<size_t>(pitch*height);
    Bytes decoded;
    std::span<const uint8_t> image;
    if (flags&1) {
      CArcCompress arc{};
      Require(ArcReadHeader(movie.data(),movie.size(),arc) && arc.expanded_size==bytes,
              "Invalid compressed MV image");
      decoded=Expand(movie.first(arc.compressed_size));
      image=decoded;
      movie=movie.subspan(arc.compressed_size);
    } else {
      Require(movie.size()>=bytes,"Truncated MV image");
      image=movie.first(bytes);
      movie=movie.subspan(bytes);
    }
    const auto left=std::max<int64_t>(0,-x),top=std::max<int64_t>(0,-y);
    const auto right=std::min<int64_t>(width,int64_t(Width)-x),
               bottom=std::min<int64_t>(height,int64_t(Height)-y);
    if (left<right && top<bottom)
      for (auto row=top;row<bottom;row++)
        std::copy_n(image.begin()+row*pitch+left,right-left,
                    canvas.begin()+(row+y)*Width+x+left);
    if (!clock) clock=ticks;
    // Reject nonsensical gaps before they exhaust the host's disk space.
    Require(__int128(ticks)-*clock<=__int128(FrameTicks)*10000000,
            "MV timestamp gap exceeds ten million frames");
    while (*clock<=ticks) {
      frame(canvas); count++;
      Require(*clock<=std::numeric_limits<int64_t>::max()-FrameTicks,"MV timestamp overflow");
      *clock+=FrameTicks;
    }
  }
  return count;
}

static double Frequency(uint8_t note)
{
  // Downloads/Linux/TOSZ.CPP::ona2freq, indexed by signed note plus 128.
  static constexpr std::array<uint64_t,256> bits{
#include "TOSZNotes.inc"
  };
  return std::bit_cast<double>(bits[note^128]);
}

static void PutBE(Bytes &bytes,size_t pos,uint32_t value,size_t count)
{
  for (size_t i=0;i<count;i++) bytes.at(pos+i)=value>>(8*(count-1-i));
}

void AudioSegments(std::span<const uint8_t> events,
                   const std::function<void(std::span<const uint8_t>)> &segment)
{
  Require(events.size()>=18 && !(events.size()%9),"Invalid AU note-event file");
  const auto start=std::bit_cast<int64_t>(ReadLE(events,0,8));
  const auto finish=std::bit_cast<int64_t>(ReadLE(events,events.size()-9,8));
  auto sample=[&](int64_t ticks) {
    const auto elapsed=__int128(ticks)-start;
    Require(elapsed>=0 && elapsed<__int128(ArchiveLimit)*49710/(2*SampleRate),
            "AU timestamp outside supported duration");
    return size_t(double(elapsed)/49710.0*SampleRate);
  };
  const size_t count=sample(finish)+1;
  Require(count>1,"AU recording has no duration");
  constexpr size_t limit=0x007ff000;
  Bytes snd(24+2*std::min(count,limit));
  snd[0]='.';snd[1]='s';snd[2]='n';snd[3]='d';
  PutBE(snd,4,24,4); PutBE(snd,12,3,4); PutBE(snd,16,SampleRate,4); PutBE(snd,20,1,4);
  size_t pos=0,total=0;
  auto emit=[&](int16_t value) {
    PutBE(snd,24+2*pos,uint16_t(value),2);
    pos++; total++;
    if (pos==limit || total==count) {
      PutBE(snd,8,pos*2,4);
      segment(std::span(snd).first(24+2*pos));
      pos=0;
    }
  };
  double phase=0;
  constexpr double amp=2147483647.0*0.1;
  auto previous=start;
  for (size_t at=9;at<events.size();at+=9) {
    const auto ticks=std::bit_cast<int64_t>(ReadLE(events,at,8));
    Require(ticks>=previous,"AU note events are out of order");
    const auto end=sample(ticks);
    const auto freq=Frequency(events[at-1]);
    if (total<end && !freq) phase=0;
    const double step=2.0/SampleRate*freq;
    while (total<end) {
      const auto value=freq ? int32_t(phase>=1.0 ? -amp : amp)>>16 : 0;
      emit(static_cast<int16_t>(value));
      phase+=step;
      while (phase>=2.0) phase-=2.0;
    }
    previous=ticks;
  }
  emit(0);
}

std::string NumberedName(std::string_view pattern,size_t index)
{
  std::string result;
  bool found=false;
  for (size_t i=0;i<pattern.size();i++) {
    if (pattern[i]!='%') {result+=pattern[i]; continue;}
    if (++i==pattern.size()) throw std::runtime_error("Incomplete file-number format");
    if (pattern[i]=='%') {result+='%';continue;}
    Require(!found,"Only one file-number conversion is supported");
    found=true;
    const char padding=pattern[i]=='0'?'0':' ';
    unsigned width=0;
    while (i<pattern.size() && pattern[i]>='0' && pattern[i]<='9') {
      width=width*10+(pattern[i++]-'0');
      Require(width<=32,"File-number format width is too large");
    }
    Require(i<pattern.size() && (pattern[i]=='d' || pattern[i]=='u'),"Invalid file-number conversion");
    auto number=std::to_string(index);
    if (width>number.size()) result.append(width-number.size(),padding);
    result+=number;
  }
  return result;
}
}
