#include <algorithm>
#include <charconv>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

struct Block { int start,end; std::string id,type; };
int integer(const std::string& s,int max) {
 int n{};auto r=std::from_chars(s.data(),s.data()+s.size(),n);
 if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size()||n<0||n>max)throw std::runtime_error("invalid number: "+s);
 return n;
}
int hour(const std::string&s) {
 if(s.size()!=5||s[2]!=':')throw std::runtime_error("expected HH:MM: "+s);
 int h=integer(s.substr(0,2),24),m=integer(s.substr(3),59);
 if(h==24&&m)throw std::runtime_error("time exceeds day: "+s);
 return 60*h+m;
}
std::string hh(int n) {
 char out[20];std::snprintf(out,sizeof out,"%02d:%02d",n/60,n%60);return out;
}
bool valid(const std::string&s) {
 return !s.empty()&&s.size()<=80&&s.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.")==std::string::npos;
}
int main(int argc,char**argv) {
 try {
  if(argc!=7)throw std::runtime_error("usage: meeting-room-turnover FILE OPEN CLOSE EARLIEST MEETING_MIN TURNOVER_MIN");
  int open=hour(argv[2]),closed=hour(argv[3]),earliest=hour(argv[4]),length=integer(argv[5],1440),turnover=integer(argv[6],1440);
  if(open>=closed||!length)throw std::runtime_error("empty business day or meeting");
  std::ifstream in(argv[1]);if(!in)throw std::runtime_error("cannot open file");
  std::map<std::string,std::vector<Block>> rooms;
  std::set<std::pair<std::string,std::string>> ids;
  int rows=0;
  for(std::string line;std::getline(in,line);){
   std::istringstream parse(line);std::string type,room,id,a,b,prep,clean,extra;
   if(!(parse>>type)||type.front()=='#')continue;
   if(++rows>2000)throw std::runtime_error("too many data rows");
   if(!(parse>>room)||!valid(room))throw std::runtime_error("invalid room");
   if(type=="room"){
    if((parse>>extra)||!rooms.try_emplace(room).second)throw std::runtime_error("invalid or duplicate room: "+room);
    continue;
   }
   if(type!="booking"&&type!="closure")throw std::runtime_error("unknown row type: "+type);
   if(!(parse>>id>>a>>b)||!valid(id)||!ids.emplace(room,id).second)throw std::runtime_error("invalid or duplicate block ID");
   auto roomIter=rooms.find(room);
   if(roomIter==rooms.end())throw std::runtime_error("undeclared room: "+room);
   int start=hour(a),end=hour(b);
   if(start>=end)throw std::runtime_error("block must have positive duration: "+id);
   if(type=="booking"){
    if(!(parse>>prep>>clean))throw std::runtime_error("missing setup and cleanup for "+id);
    start-=integer(prep,1440);end+=integer(clean,1440);
    if(start<0||end>1440)throw std::runtime_error("booking and buffers must fit within one day: "+id);
   }
   if(parse>>extra)throw std::runtime_error("unexpected fields: "+id);
   roomIter->second.push_back({start,end,id,type});
  }
  if(in.bad()||!in.eof())throw std::runtime_error("could not read file");
  if(rooms.empty())throw std::runtime_error("no rooms declared");
  int conflicts=0;
  for(auto& [room,blocks]:rooms){
   std::sort(blocks.begin(),blocks.end(),[](const auto&a,const auto&b){return std::tie(a.start,a.end,a.id)<std::tie(b.start,b.end,b.id);});
   for(std::size_t i=0;i<blocks.size();++i){
    const auto& first=blocks[i];
    if(first.type=="booking"&&(first.start<open||first.end>closed)){
     std::cout<<"OUTSIDE_HOURS "<<room<<' '<<first.id<<" occupied="<<hh(first.start)<<'-'<<hh(first.end)<<'\n';
     ++conflicts;
    }
    for(std::size_t j=i+1;j<blocks.size()&&blocks[j].start<first.end;++j){
     const auto&second=blocks[j];
     if(first.type=="closure"&&second.type=="closure")continue;
     ++conflicts;
     std::cout<<"CONFLICT "<<room<<' '<<first.id<<' '<<second.id<<" overlap="<<hh(second.start)<<'-'<<hh(std::min(first.end,second.end))<<'\n';
    }
   }
   int next=std::max(open,earliest);
   for(const auto& block:blocks){
    if(block.end<=next||block.start>=closed)continue;
    if(next+length+turnover<=block.start)break;
    next=block.end;
   }
   std::cout<<"NEXT "<<room<<' ';
   if(next+length+turnover<=closed)
    std::cout<<"meeting="<<hh(next)<<'-'<<hh(next+length)<<" room_free_at="<<hh(next+length+turnover)<<'\n';
   else std::cout<<"none\n";
  }
  std::cout<<"TOTAL conflicts="<<conflicts<<'\n';return conflicts?1:0;
 }catch(const std::exception&e){std::cerr<<"error: "<<e.what()<<'\n';return 2;}
}
