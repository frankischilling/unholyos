#include "TOSZ.hpp"
#include "../Kernel/Compress.UHPP"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <sys/wait.h>
#include <unistd.h>

namespace fs=std::filesystem;

static void Check(bool okay,const char *message)
{
  if (!okay) throw std::runtime_error(message);
}

static void Put(Bytes &out,uint64_t value,size_t count)
{
  for (size_t i=0;i<count;i++) out.push_back(value>>(8*i));
}

static uint64_t Hash(std::span<const uint8_t> bytes)
{
  uint64_t hash=14695981039346656037ULL;
  for (auto b:bytes) hash=(hash^b)*1099511628211ULL;
  return hash;
}

static void Write(const fs::path &name,std::span<const uint8_t> bytes)
{
  std::ofstream f(name,std::ios::binary);
  Check(bool(f.write(reinterpret_cast<const char *>(bytes.data()),bytes.size())),"Test write failed");
}

static Bytes Pack(std::span<const uint8_t> bytes)
{
  Bytes out(bytes.size()+ARC_WRITE_OVERHEAD);
  CArcEncodeCtrl ctrl{};
  const auto n=ArcCompressBuf(bytes.data(),bytes.size(),out.data(),out.size(),ctrl);
  Check(n!=0,"Test archive compression failed");
  out.resize(n);return out;
}

template<class Callback> static void Reject(Callback callback)
{
  bool rejected=false;
  try {callback();} catch (const std::runtime_error &) {rejected=true;}
  Check(rejected,"Malformed recording or archive was accepted");
}

static void Record(Bytes &movie,int64_t t,int32_t x,int32_t y,int32_t width,
                   int32_t height,uint8_t color,bool compressed,bool palette=false)
{
  const int32_t pitch=(width+7)&~7;
  Put(movie,t,8);Put(movie,uint32_t(x),4);Put(movie,uint32_t(y),4);
  Put(movie,width,4);Put(movie,pitch,4);Put(movie,height,4);
  Put(movie,(compressed?1:0)|(palette?2:0),4);
  if (palette) movie.insert(movie.end(),128,0xAB);
  Bytes image(size_t(pitch)*height,0xF0);
  for (int32_t row=0;row<height;row++)
    std::fill_n(image.begin()+row*pitch,width,color);
  if (compressed) image=Pack(image);
  movie.insert(movie.end(),image.begin(),image.end());
}

static std::vector<Bytes> MovieTests(const fs::path &dir)
{
  Bytes movie,next;
  constexpr int64_t t=0xffffffffLL-1000;
  Record(movie,t,-2,478,6,4,0xE2,false,true);
  Record(movie,t+2*Tosz::FrameTicks,638,0,8,4,0x95,true);
  Record(next,t+3*Tosz::FrameTicks,24,24,8,4,0x0F,true);
  Write(dir/"VID000.MV",movie);Write(dir/"VID001.MV",next);
  std::optional<int64_t> clock;
  std::vector<Bytes> frames;
  auto emit=[&](std::span<const uint8_t> canvas) {frames.push_back(Tosz::Bitmap(canvas));};
  Check(Tosz::MovieFrames(movie,clock,emit)==3 && Tosz::MovieFrames(next,clock,emit)==1 &&
        *clock==t+4*Tosz::FrameTicks,"MV frame-clock progression differs");
  Check(frames[1]==frames[2] && frames[0]!=frames[1] && frames[3]!=frames[2],
        "MV deltas or segment canvas reset differ");
  for (const auto &bmp:frames)
    Check(HasBytes(bmp,0,"BM") && ReadLE(bmp,2,4)==bmp.size() && ReadLE(bmp,10,4)==118 &&
          ReadLE(bmp,18,4)==640 && ReadLE(bmp,22,4)==480 && ReadLE(bmp,30,4)==2,
          "MV RLE4 BMP header differs");
  movie.pop_back();
  Reject([&] {std::optional<int64_t> c;Tosz::MovieFrames(movie,c,[](auto){});});
  auto bad=next;bad[20]=1;
  Reject([&] {std::optional<int64_t> c;Tosz::MovieFrames(bad,c,[](auto){});});
  return frames;
}

static Bytes AudioTests(const fs::path &dir)
{
  Bytes events;
  constexpr int64_t t=0x100000000LL;
  for (const auto &[offset,note]:std::array<std::pair<int64_t,uint8_t>,5>{{
      {0,60},{49710/4,128},{49710/2,64},{49710*3/4,67},{49710,128}}}) {
    Put(events,t+offset,8);Put(events,note,1);
  }
  Write(dir/"AUDIO.AU",events);
  Bytes snd;
  Tosz::AudioSegments(events,[&](std::span<const uint8_t> bytes) {snd.assign(bytes.begin(),bytes.end());});
  Check(snd.size()==24+8001*2 && HasBytes(snd,0,".snd") && snd[7]==24 &&
        snd[15]==3 && snd[18]==0x1F && snd[19]==0x40 && snd[23]==1 &&
        snd[24]==0x0C && snd[25]==0xCC && !snd.back(),"AU waveform or SND header differs");
  Check(std::all_of(snd.begin()+24+2*2000,snd.begin()+24+2*3999,[](auto b){return !b;}),
        "AU rest contains nonzero samples");
  Write(dir/"AUD000.SND",snd);
  events.pop_back();Reject([&] {Tosz::AudioSegments(events,[](auto){});});
  return snd;
}

static int Run(const fs::path &exe,const fs::path &cwd,std::vector<std::string> args,
               const fs::path &mock={})
{
  args.insert(args.begin(),exe.string());
  std::vector<char *> argv;
  for (auto &arg:args) argv.push_back(arg.data());
  argv.push_back(nullptr);
  auto pid=fork();Check(pid>=0,"Test fork failed");
  if (!pid) {
    if (chdir(cwd.c_str())) _exit(126);
    if (!mock.empty()) {
      std::string path=mock.string()+":"+(getenv("PATH")?getenv("PATH"):"");
      setenv("PATH",path.c_str(),1);setenv("TOSZ_CAPTURE",(cwd/"capture").c_str(),1);
    }
    execv(argv[0],argv.data());_exit(127);
  }
  int status;pid_t waited;
  do {waited=waitpid(pid,&status,0);} while (waited<0 && errno==EINTR);
  return waited==pid && WIFEXITED(status)?WEXITSTATUS(status):255;
}

static int MockFFmpeg(int argc,char **argv)
{
  if (getenv("TOSZ_MOCK_FAIL")) return 9;
  const fs::path capture=getenv("TOSZ_CAPTURE");
  fs::create_directories(capture);
  bool video=false,audio=false;
  std::string input;
  for (int i=1;i<argc-1;i++) {
    const std::string_view arg=argv[i];
    if (arg=="-framerate") video=true;
    if (arg=="-ar") audio=true;
    if (arg=="-i") input=argv[++i];
  }
  if (video || audio) {
    const size_t count=video?100000:1;
    for (size_t i=0;i<count;i++) {
      const auto file=fs::path(video?Tosz::NumberedName(input,i):input);
      if (!fs::exists(file)) {Check(i>0,"FFmpeg input was not created");break;}
      size_t n=0;
      const auto prefix=video?"frame":"audio";
      const auto ext=video?".bmp":".snd";
      while (fs::exists(capture/(prefix+std::to_string(n)+ext))) n++;
      fs::copy_file(file,capture/(prefix+std::to_string(n)+ext));
    }
  }
  Write(argv[argc-1],Bytes{'M','P','4'});
  return 0;
}

static void MediaCLI(const fs::path &exe,const fs::path &dir,const fs::path &mock,
                     const std::vector<Bytes> &frames,const Bytes &snd,bool recorded)
{
  fs::create_directories(dir/"capture");
  Check(!Run(exe,dir,{"-mp4","VID%03d.MV",recorded?"AUDIO.AU":"AUD%03d.SND","movie.mp4"},mock),
        "TOSZ movie conversion failed");
  Check(FileRead(dir/"movie.mp4")==Bytes{'M','P','4'},"TOSZ did not publish the movie");
  for (size_t i=0;i<frames.size();i++)
    Check(FileRead(dir/"capture"/("frame"+std::to_string(i)+".bmp"))==frames[i],
          "TOSZ CLI BMP differs from media decoder");
  Check(!fs::exists(dir/"capture"/("frame"+std::to_string(frames.size())+".bmp")) &&
        FileRead(dir/"capture/audio0.snd")==snd,"TOSZ CLI frame count or PCM differs");
  fs::remove_all(dir/"capture");
}

int main(int argc,char **argv)
{
  if (fs::path(argv[0]).filename()=="ffmpeg") return MockFFmpeg(argc,argv);
  try {
    Check(argc==5 || argc==7,"Usage: TestTOSZ TOSZ download-TOSZ StartOS.HC.Z KDbg.HC.Z [stock-TOSZ stock-download-TOSZ]");
    std::string temp=(fs::temp_directory_path()/"unholy-tosz-test-XXXXXX").string();
    Check(mkdtemp(temp.data())!=nullptr,"Cannot create test directory");
    const fs::path dir=temp;
    try {
      const auto exe=fs::absolute(argv[1]),download=fs::absolute(argv[2]);
      fs::create_symlink(fs::canonical("/proc/self/exe"),dir/"ffmpeg");
      const auto start=FileRead(argv[3]),dbg=FileRead(argv[4]);
      Check(Hash(Tosz::Expand(start))==0x68B531597D446B26ULL &&
            Hash(Tosz::Expand(dbg))==0x131A1E9E8E8A790DULL,"Stock archive hash differs");
      const auto ascii=Pack(Bytes{'a',5,31,0xF0,'z'});
      Write(dir/"words file.Z",ascii);
      Check(!Run(exe,dir,{"-ascii","words file.Z","text file"}) &&
            FileRead(dir/"text file")==Bytes{'a',32,0xF0,'z'} && fs::exists(dir/"words file.Z"),
            "TOSZ explicit ASCII output differs");
      Write(dir/"StartOS.HC.Z",start);
      Check(!Run(download,dir,{"StartOS.HC.Z"}) && !fs::exists(dir/"StartOS.HC.Z") &&
            FileRead(dir/"StartOS.HC")==Tosz::Expand(start),"TOSZ default expansion differs");
      auto malformed=start;malformed.pop_back();Write(dir/"broken.Z",malformed);
      Check(Run(exe,dir,{"broken.Z","text file"})!=0 && fs::exists(dir/"broken.Z") &&
            FileRead(dir/"text file")==Bytes{'a',32,0xF0,'z'},"Invalid archive damaged a file");
      Reject([] {Tosz::NumberedName("%s",0);});
      Check(Tosz::NumberedName("VID%03d.MV",7)=="VID007.MV","Numbered MV name differs");
      const auto frames=MovieTests(dir);const auto snd=AudioTests(dir);
      constexpr uint64_t expected[]{0x7a3ecfb8ba43be3bULL,0x2470e55b7820f4a3ULL,
                                    0x2470e55b7820f4a3ULL,0x855b2aeab4b20b83ULL};
      for (size_t i=0;i<frames.size();i++)
        Check(Hash(frames[i])==expected[i],"Movie frame differs from original TOSZ");
      Check(Hash(snd)==0x182b7dd5e9814aadULL,"Recorded audio differs from original TOSZ");
      for (const auto &f:frames) std::cout<<"BMP hash "<<std::hex<<Hash(f)<<'\n';
      std::cout<<"SND hash "<<std::hex<<Hash(snd)<<std::dec<<'\n';
      MediaCLI(exe,dir,dir,frames,snd,false);MediaCLI(download,dir,dir,frames,snd,true);
      Check(!Run(exe,dir,{"-bmp"},dir) && !Run(exe,dir,{"-snd"},dir) &&
            FileRead(dir/"VIDEO.MP4")==Bytes{'M','P','4'} &&
            FileRead(dir/"AUDIO.MP4")==Bytes{'M','P','4'},"Standalone media modes failed");
      fs::remove_all(dir/"capture");
      Write(dir/"VIDEO.MP4",Bytes{'o','l','d'});
      setenv("TOSZ_MOCK_FAIL","1",1);
      const int failed=Run(exe,dir,{"-bmp"},dir);
      unsetenv("TOSZ_MOCK_FAIL");
      Check(failed!=0 && FileRead(dir/"VIDEO.MP4")==Bytes{'o','l','d'},
            "FFmpeg failure damaged the existing output");
      if (argc==7) {
        MediaCLI(fs::absolute(argv[5]),dir,dir,frames,snd,false);
        MediaCLI(fs::absolute(argv[6]),dir,dir,frames,snd,true);
        std::cout<<"Original TOSZ movie BMP and SND inputs are byte-identical\n";
      }
      fs::remove_all(dir);
    } catch (...) {fs::remove_all(dir);throw;}
    std::cout<<"TOSZ archive, MV, AU and conversion pipeline checks passed\n";
    return 0;
  } catch (const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
