#include <regex>
#include <arpa/inet.h>
#include <unistd.h>
#include <algorithm>
#include <cassert>
#include <csignal>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
using namespace std;

constexpr char pattern[]="0*(10*10*)*";
enum State {Even, Odd, Accept, Reject};
const string name[]={"qEven","qOdd","Accept","Reject"};
struct Rule {State from; char read,write,move; State to;};
constexpr Rule rules[]={
 {Even,'0','0','R',Even},{Even,'1','1','R',Odd},{Even,'_','_','S',Accept},
 {Odd,'0','0','R',Odd},{Odd,'1','1','R',Even},{Odd,'_','_','S',Reject}
};
struct Frame {State state; size_t head; const Rule* next;};
bool valid(const string& s){return s.size()<=32 && s.find_first_not_of("01")==string::npos;}
vector<Frame> trace(string tape){
 if(!valid(tape)) throw invalid_argument("Invalid tape");
 tape+='_';
 vector<Frame> frames;
 State state=Even;
 size_t head=0;
 while(state==Even || state==Odd){
    if(frames.size()>=33) throw logic_error("Step limit");
    auto rule=find_if(begin(rules),end(rules),[&](const Rule& r){
        return r.from==state && r.read==tape.at(head);
    });
    if(rule==end(rules)) throw logic_error("Missing rule");
    frames.push_back({state,head,rule});
    tape[head]=rule->write;
    if(rule->move=='R') ++head;
    state=rule->to;
 }
 frames.push_back({state,head,nullptr});
 return frames;
}

string css;
string page(string bits,int step,bool error){
 auto frames=trace(bits);
 int last=int(frames.size())-1;
 step=clamp(step,0,last);
 auto f=frames[step];
 auto active=f.next ? f.next : frames[step-1].next;
 string tape=bits+"_";
 ostringstream h;
 h<<R"(<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content="width=device-width, initial-scale=1"><title>Parity · Turing machine</title><style>)"<<css<<R"(</style>
<header><b><i>01</i> Parity</b> Turing machine simulator</header>
<main><h1>Even number of ones</h1>
<p>Full-string regex <code>)" << pattern << R"(</code> · Each 1 switches the state. Each 0 keeps it the same. At the blank, the machine accepts if the count is even.</p>
<section><form action="/" method=get><label for=bits>Binary input</label>
<input id=bits name=bits aria-describedby=rules pattern="[01]{0,32}" title="Enter up to 32 digits using only 0 and 1. Leave empty for the empty string." autocomplete=off value=")"<<bits<<R"("><button>Load tape</button></form>
<small id=rules><b>Input</b> · 0–32 digits using only 0 and 1. Leave empty for the empty string.<br><b>Start</b> · qEven, head at cell 0. The machine adds the blank (_). Do not type it.</small>)";
 if(error) h<<"<p role=alert>Invalid input. Use up to 32 binary digits. Showing the example.</p>";
 h<<"</section><section><div class=row><strong>Machine tape</strong><b>Head at cell "<<f.head<<"</b><b>Cycle "<<step<<" / "<<last<<"</b></div><div class=tape>";
 for(size_t i=0;i<tape.size();++i){
    h<<"<div class="<<(i==f.head?"head":i<f.head?"past":"future")<<"><small>"<<i<<"</small><b>"<<tape[i]<<"</b>"<<(i==f.head?"▲ Head":"")<<"</div>";
 }
 h<<"</div><div class=info>Current state <strong>"<<name[f.state]<<"</strong> &nbsp; ";
 if(f.next) h<<"Next rule · Read <b>"<<active->read<<"</b> → Write <b>"<<active->write<<"</b> → "
              <<(active->move=='R'?"Move right":"Stay")<<" → <b>"<<name[active->to]<<"</b>";
 else h<<count(bits.begin(),bits.end(),'1')<< " total 1s · "<<(f.state==Accept?"even":"odd")<<" parity. Halted at the blank.";
 h<<"</div><nav>";
 auto control=[&](string label,int target,string style){
    if(target==step) h<<"<button disabled>"<<label<<"</button>";
    else h<<"<a class='"<<style<<"' href='/?bits="<<bits<<"&amp;step="<<target<<"'>"<<label<<"</a>";
 };
 control("← Back",max(0,step-1),"");
 control("Step 1 cycle →",min(last,step+1),"primary");
 control("Run to end",last,"dark");
 control("Reset",0,"");
 h<<"</nav></section><article><section><strong>State diagram</strong>";
 h<<R"svg(<svg viewBox="0 0 400 230" role="img" aria-label="Zero loops, one switches states, blank halts">
 <defs><marker id="arrow" markerWidth="7" markerHeight="7" refX="6" refY="3" orient="auto"><path d="M0 0L6 3L0 6Z" fill="#576c81"/></marker></defs>)svg";
 const char* paths[]={"M65 67C-3 7 135 7 95 55","M132 76Q200 16 268 76","M92 135V179",
 "M335 67C403 7 265 7 305 55","M268 110Q200 170 132 110","M308 135V179"};
 for(int i=0;i<6;++i)
    h<<"<path d='"<<paths[i]<<"' fill=none stroke='"<<(active==rules+i?"#d55b19":"#78889c")<<"' stroke-width="<<(active==rules+i?3:2)<<" marker-end='url(#arrow)'/>";
 h<<"<text x=73 y=20>0</text><text x=327 y=20>0</text><text x=200 y=37>1</text><text x=200 y=160>1</text>";
 for(int i=0;i<4;++i){
    int x=i%2?308:92,y=i<2?93:200;
    h<<"<rect x="<<x-44<<" y="<<y-(i<2?42:20)<<" width=88 height="<<(i<2?84:40)
     <<" rx="<<(i<2?42:12)<<" stroke='#087568' fill='"<<(i==f.state?"#087568":"white")<<"'/><text x="<<x<<" y="<<y+5<<" fill='"<<(i==f.state?"white":"#142c43")<<"'>"<<name[i]<<"</text>";
    if(i<2) h<<"<text x="<<x+34<<" y=162>blank</text>";
 }
 h<<"</svg><small>Teal marks the current state. Orange marks the "<<(f.next?"next":"last")<<" rule.</small></section>"
   <<"<section><strong>Transition table</strong><table><thead><tr><th>State<th>Read<th>Write<th>Move<th>Next</thead><tbody>";
 for(auto& r:rules)
    h<<"<tr"<<(&r==active?" class=active":"")<<"><td>"<<name[r.from]<<"<td>"<<r.read<<"<td>"<<r.write<<"<td>"<<(r.move=='R'?"Right":"Stay")<<"<td>"<<name[r.to];
 h<<"</tbody></table><small>Highlighted row · "<<(f.next?"next transition":"last transition")<<"</small></section></article></main></html>";
 return h.str();
}

string render(string url){
 if(url=="/") return page("10110",0,false);
 if(url.rfind("/?bits=",0)!=0) return "";
 auto pos=url.find('&');
 string bits=url.substr(7,pos-7);
 if(!valid(bits)) return page("10110",0,true);
 int step=0;
 if(pos!=string::npos && url.compare(pos,6,"&step=")==0){
    string n=url.substr(pos+6);
    if(!n.empty() && n.size()<=2 && n.find_first_not_of("0123456789")==string::npos)
        step=stoi(n);
 }
 return page(bits,step,false);
}

void serve(int client){
 timeval timeout{2,0};
 setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout);
 string req;
 char buffer[2048];
 while(req.size()<8192 && req.find("\r\n\r\n")==string::npos){
    auto n=recv(client,buffer,sizeof buffer,0);
    if(n<=0) return;
    req.append(buffer,n);
 }
 istringstream in(req);
 string method,url;
 in>>method>>url;
 string body=method=="GET"?render(url):"";
 string reply=string("HTTP/1.1 ")+(body.empty()?"404 Not Found":"200 OK")+
    "\r\nContent-Type: text/html; charset=utf-8\r\nConnection: close\r\nContent-Length: "+to_string(body.size())+"\r\n\r\n"+body;
 size_t offset=0;
 while(offset<reply.size()){
    auto n=send(client,reply.data()+offset,reply.size()-offset,0);
    if(n<=0) return;
    offset+=n;
 }
}

int main(int argc,char** argv){
 ifstream file("style.css");
 if(!file) return 1;
 css=string(istreambuf_iterator<char>(file),{});
 if(argc==2 && string(argv[1])=="--test"){
    const regex language(pattern);
    for(State state : {Even,Odd,Accept,Reject}){
        for(char symbol : string("01_")){
            auto matches=count_if(begin(rules),end(rules),[=](const Rule& r){
                return r.from==state && r.read==symbol;
            });
            assert(matches==((state==Even || state==Odd)?1:0));
        }
    }
    auto verify=[&](string bits){
        auto frames=trace(bits);
        assert(frames.size()==bits.size()+2);
        assert((frames.back().state==Accept)==regex_match(bits,language));
        int ones=0;
        for(size_t i=0;i<=bits.size();++i){
            auto f=frames[i];
            assert(f.head==i && f.state==(ones%2?Odd:Even));
            assert(f.next->read==(bits+"_")[i] && f.next->write==f.next->read);
            if(i<bits.size() && bits[i]=='1') ++ones;
        }
        assert(frames.back().state==(ones%2?Reject:Accept));
        assert(frames.back().head==bits.size() && !frames.back().next);
    };
    for(int i=1;i<2048;++i){
        string bits;
        for(int n=i;n>1;n/=2) bits+=n%2?'1':'0';
        verify(bits);
    }
    verify(string(32,'1')); verify(string(31,'1')+"0");
    assert(!valid("2") && !valid("_") && !valid("0 1") && !valid(string(33,'0')));
    for(const string& bits : {string(""),string("101"),string("100"),string(32,'1')}){
        const auto frames=trace(bits);
        const string base="/?bits="+bits;
        for(size_t i=0;i<frames.size();++i){
            const auto f=frames[i];
            const string html=render(base+"&step="+to_string(i));
            auto has=[&](const string& s){ return html.find(s)!=string::npos; };
            assert(has("Cycle "+to_string(i)+" / "+to_string(frames.size()-1)));
            assert(has("Current state <strong>"+name[f.state]));
            const string tape=bits+"_";
            for(size_t j=0;j<tape.size();++j){
                string kind=j==f.head?"head":j<f.head?"past":"future";
                assert(has("class="+kind+"><small>"+to_string(j)+"</small><b>"+tape[j]+"</b>"));
            }
            const Rule& r=*(f.next?f.next:frames[i-1].next);
            assert(has("<tr class=active><td>"+name[r.from]+"<td>"+r.read+"<td>"+r.write+
                       "<td>"+(r.move=='R'?"Right":"Stay")+"<td>"+name[r.to]));
            if(f.next){
                assert(has(base+"&amp;step="+to_string(i+1)+"'>Step 1 cycle"));
                assert(has(base+"&amp;step="+to_string(frames.size()-1)+"'>Run to end"));
            }else{
                assert(has("<button disabled>Step 1 cycle"));
                assert(has("<button disabled>Run to end"));
            }
        }
    }
    for(const string& bad : {string("2"),string("_"),string("1+0"),string(33,'1')})
        assert(render("/?bits="+bad).find("role=alert")!=string::npos);
    assert(render("/?bits=&step=1").find("even parity")!=string::npos);
    assert(render("/?bits=1&step=2").find("odd parity")!=string::npos);
    cout<<"All tests passed. Deterministic table verified. 2049 inputs matched regex expectations.\n"; return 0;
 }
 signal(SIGPIPE,SIG_IGN);
 int server=socket(AF_INET,SOCK_STREAM,0);
 sockaddr_in addr{};
 addr.sin_family=AF_INET;
 addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 socklen_t len=sizeof addr;
 if(::bind(server,reinterpret_cast<sockaddr*>(&addr),len)<0 || listen(server,16)<0 ||
    getsockname(server,reinterpret_cast<sockaddr*>(&addr),&len)<0){
    perror("Local server"); return 1;
 }
 string url="http://127.0.0.1:"+to_string(ntohs(addr.sin_port))+"/";
 cout<<"Open "<<url<<" in your browser. Press Control-C to stop."<<endl;
 if(argc==1 && system(("open "+url).c_str())!=0) cerr<<"Open the address above manually.\n";
 while(true){
    int client=accept(server,nullptr,nullptr);
    if(client<0) break;
    serve(client);
    close(client);
 }
 close(server);
}
