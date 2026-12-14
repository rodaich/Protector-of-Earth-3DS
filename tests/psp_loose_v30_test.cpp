#include "psp_loose_v30.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
int main(int argc,char **argv){
 assert(argc==2);
 ben10::v30::LooseDisc disc(argv[1]);
 auto root=disc.list("");assert(root&&root->size()==1&&(*root)[0].name=="PSP_GAME");
 auto node=disc.stat("psp_game/test");assert(node&&node->size==5);
 auto source=disc.open("psp_game/TEST");assert(source&&source->size()==5);
 char b[6]{};assert(source->read(1,b,3)==3&&std::string(b)=="ell");
 assert(source->read(5,b,1)==0);assert(!disc.open("../TEST"));
 assert(!disc.open("PSP_GAME"));assert(!disc.stat("missing"));
}
