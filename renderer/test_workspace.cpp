#include "workspace.hpp"
#include <cassert>
int main(int argc,char** argv){assert(argc==2);safs::Workspace w;assert(!w.attach("relative/MenuForge.asi"));auto p=std::filesystem::absolute(argv[1]);assert(w.attach(p/"MenuForge.asi"));assert(w.root()==p/"menuforge");assert(w.load(34)&&w.current()&&w.page()==34);assert(w.load(41)&&w.page()==41);assert(!w.load(44)&&!w.current());}
