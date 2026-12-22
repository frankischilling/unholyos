#include "GodText.hpp"

int main(int argc,char **argv)
{
  try {
    const auto text=GodText(argc,argv,"Bible.TXT","Bible.TXT");
    std::random_device random("/dev/urandom");
    const auto line=std::uniform_int_distribution<unsigned>(1,100000)(random);
    std::cout<<"Line "<<line<<":\n"<<Passage(text,line);
    return !std::cout;
  } catch (const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
  }
}
