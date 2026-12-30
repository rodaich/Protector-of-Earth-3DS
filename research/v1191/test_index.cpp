#include "psp_script_index_v1191.hpp"
#include <cassert>
int main(int argc,char**argv){
 assert(argc==2||argc==3);psp::v1191::Reader r;
 if(argc==3){assert(!r.open(argv[1]));return 0;}
 assert(r.open(argv[1]));unsigned total=0;
 for(unsigned i=0;i<r.archives();++i){
  psp::v1191::Archive a,b;assert(r.archive_at(i,a));assert(r.find_archive(a.fi_sha,b));
  assert(a.first==b.first&&a.count==b.count);
  for(unsigned j=0;j<a.count;++j){
   psp::v1191::Record x,y;assert(r.record_at(a,j,x));assert(r.find_record(a,x.offset,y));assert(x.raw_sha==y.raw_sha);
   assert(r.find_record(a,x.offset+4*x.words-1,y));assert(x.raw_sha==y.raw_sha);
   ++total;
  }
 }
 assert(total==r.records());
}
