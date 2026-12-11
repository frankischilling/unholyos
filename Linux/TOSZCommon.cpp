#include "TOSZ.hpp"

#include <cerrno>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sys/wait.h>
#include <unistd.h>

namespace fs=std::filesystem;

namespace {
class TempDir
{
  fs::path path;
public:
  explicit TempDir(const fs::path &parent)
  {
    auto name=(parent/".tosz-XXXXXX").string();
    if (!mkdtemp(name.data())) throw std::runtime_error("Cannot create TOSZ temporary directory");
    path=name;
  }
  ~TempDir() { std::error_code ec;fs::remove_all(path,ec); }
  TempDir(const TempDir &)=delete;
  TempDir &operator=(const TempDir &)=delete;
  const fs::path &Path() const {return path;}
};

void WriteFile(const fs::path &path,std::span<const uint8_t> bytes)
{
  std::ofstream out(path,std::ios::binary|std::ios::trunc);
  if (!out || !out.write(reinterpret_cast<const char *>(bytes.data()),bytes.size()))
    throw std::runtime_error("Cannot write "+path.string());
  out.close();
  if (!out) throw std::runtime_error("Cannot close "+path.string());
}

void FFmpeg(std::vector<std::string> args)
{
  args.insert(args.begin(),{"ffmpeg","-nostdin","-y"});
  std::vector<char *> argv;
  for (auto &s:args) argv.push_back(s.data());
  argv.push_back(nullptr);
  const auto pid=fork();
  if (pid<0) throw std::runtime_error("Cannot start ffmpeg");
  if (!pid) {execvp(argv[0],argv.data());_exit(127);}
  int status;
  pid_t waited;
  do {waited=waitpid(pid,&status,0);} while (waited<0 && errno==EINTR);
  if (waited!=pid || !WIFEXITED(status) || WEXITSTATUS(status))
    throw std::runtime_error("ffmpeg failed; install ffmpeg with H.264/AAC support");
}

template<class Callback>
void ForFiles(std::string_view pattern,const Callback &callback)
{
  auto first=Tosz::NumberedName(pattern,0);
  const bool series=first!=Tosz::NumberedName(pattern,1);
  for (size_t i=0;;i++) {
    const auto path=fs::absolute(Tosz::NumberedName(pattern,i));
    if (!fs::exists(path)) {
      if (i) return;
      throw std::runtime_error("Cannot open "+path.string());
    }
    callback(path,i);
    if (!series) return;
  }
}

void Join(const fs::path &dir,const std::vector<fs::path> &segments,const fs::path &out)
{
  if (segments.empty()) throw std::runtime_error("No recording frames");
  const auto list=dir/"segments.txt";
  std::ofstream f(list);
  for (const auto &segment:segments) f<<"file '"<<segment.filename().string()<<"'\n";
  f.close();
  if (!f) throw std::runtime_error("Cannot write ffmpeg segment list");
  FFmpeg({"-f","concat","-i",list.string(),"-c","copy",out.string()});
}

void Video(std::string_view pattern,const fs::path &dir,const fs::path &out)
{
  fs::create_directory(dir);
  std::optional<int64_t> clock;
  std::vector<fs::path> segments;
  ForFiles(pattern,[&](const fs::path &path,size_t i) {
    const auto frames=dir/std::to_string(i);
    fs::create_directory(frames);
    size_t n=0;
    Tosz::MovieFrames(FileRead(path),clock,[&](std::span<const uint8_t> pixels) {
      WriteFile(frames/Tosz::NumberedName("frame%06d.bmp",n++),Tosz::Bitmap(pixels));
    });
    if (n) {
      auto segment=dir/Tosz::NumberedName("video%03d.mp4",i);
      FFmpeg({"-framerate","30000/1001","-i",(frames/"frame%06d.bmp").string(),
              "-c:v","libx264","-vf","scale=2*trunc(iw/2):-2,setsar=1",
              "-profile:v","main","-pix_fmt","yuv420p",segment.string()});
      segments.push_back(segment);
    }
    fs::remove_all(frames);
  });
  Join(dir,segments,out);
}

void Sound(std::string_view pattern,const fs::path &dir,const fs::path &out,bool recorded)
{
  fs::create_directory(dir);
  std::vector<fs::path> segments;
  const auto encode=[&](const fs::path &path,size_t i) {
    auto segment=dir/Tosz::NumberedName("audio%03d.mp4",i);
    FFmpeg({"-i",path.string(),"-ar","24000",segment.string()});
    segments.push_back(segment);
  };
  if (recorded) {
    Tosz::AudioSegments(FileRead(fs::path(pattern)),[&](std::span<const uint8_t> snd) {
      const auto i=segments.size();
      const auto path=dir/Tosz::NumberedName("note%03d.snd",i);
      WriteFile(path,snd);encode(path,i);fs::remove(path);
    });
  } else ForFiles(pattern,encode);
  Join(dir,segments,out);
}

void ConvertMedia(int argc,char **argv,bool recorded)
{
  const std::string_view mode=argv[1];
  const bool movie=mode=="-mp4",video=mode=="-bmp";
  if (argc>(movie?5:4)) throw std::runtime_error("Too many conversion arguments");
  const std::string_view mv=argc>2?argv[2]:"VID%03d.MV";
  const std::string_view audio=argc>(movie?3:2)?argv[movie?3:2]:
                                  recorded?"AUDIO.AU":"AUD%03d.SND";
  const auto out=fs::absolute(argc>(movie?4:3)?argv[movie?4:3]:
                         movie?"MOVIE.MP4":video?"VIDEO.MP4":"AUDIO.MP4");
  TempDir temp(out.parent_path());
  const auto result=temp.Path()/"result.mp4";
  if (movie) {
    const auto vid=temp.Path()/"video.mp4",snd=temp.Path()/"audio.mp4";
    Video(mv,temp.Path()/"video",vid);
    Sound(audio,temp.Path()/"audio",snd,recorded);
    FFmpeg({"-i",vid.string(),"-i",snd.string(),result.string()});
  } else if (video) Video(mv,temp.Path()/"video",result);
  else Sound(audio,temp.Path()/"audio",result,false);
  fs::rename(result,out);
}

void ExpandFile(int argc,char **argv)
{
  const bool ascii=std::string_view(argv[1])=="-ascii";
  const auto i=ascii?2:1;
  if (argc<=i || argc>i+2) throw std::runtime_error("Usage: TOSZ [-ascii] in_name [out_name]");
  const fs::path input=argv[i];
  auto output=fs::absolute(argc>i+1?fs::path(argv[i+1]):input);
  const bool remove=argc==i+1 && output.extension()==".Z";
  if (remove) output.replace_extension();
  const auto packed=FileRead(input);
  auto data=Tosz::Expand(packed,ascii);
  std::cout<<std::left<<std::setw(45)<<input.string()<<' '<<packed.size()<<"-->"<<ReadLE(packed,8,8)<<"\r\n";
  TempDir temp(output.parent_path());
  const auto result=temp.Path()/"expanded";
  WriteFile(result,data);
  fs::rename(result,output);
  if (remove) fs::remove(input);
}

void Usage(bool recorded)
{
  std::cout<<"TOSZ [-ascii] in_name [out_name]\n"
             "Expands a single TempleOS file. -ascii converts TempleOS ASCII.\n";
  if (!recorded) std::cout<<"TOSZ -bmp VID%03d.MV VIDEO.MP4\nTOSZ -snd AUD%03d.SND AUDIO.MP4\n";
  std::cout<<"TOSZ -mp4 VID%03d.MV "<<(recorded?"AUDIO.AU":"AUD%03d.SND")<<" MOVIE.MP4\n";
}
}

int ToszMain(int argc,char **argv,bool recorded_audio)
{
  if (argc==1) {Usage(recorded_audio);return 0;}
  try {
    const std::string_view mode=argv[1];
    if (mode=="-mp4" || (!recorded_audio && (mode=="-bmp" || mode=="-snd")))
      ConvertMedia(argc,argv,recorded_audio);
    else ExpandFile(argc,argv);
    return 0;
  } catch (const std::exception &e) {
    std::cerr<<"TOSZ: "<<e.what()<<'\n';
    return 1;
  }
}
