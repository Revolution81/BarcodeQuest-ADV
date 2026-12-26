// Reads EAN-13, UPC-A and UPC-E bars that are too blurred for an edge-based decoder.
// It never looks for edges. It guesses digits, blurs them the way the lens
// would, and keeps the guesses that best match the measured brightness.
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>
namespace blurry {
const int S=2,PAD=4,N=95; // samples per module, quiet modules used on each side
const char* Lc[]={"0001101","0011001","0010011","0111101","0100011","0110001","0101111","0111011","0110111","0001011"};
// Which digits use the G pattern, first digit in the high bit. In EAN-13 this
// spells the leading digit, in UPC-E (small cans) it spells the check digit.
const int eanParity[]={0,11,13,14,19,25,28,21,22,26},upceParity[]={56,52,50,49,44,38,35,42,41,37};
struct Kind{int modules,digits;const int*parity;bool upce;int total()const{return (modules+2*PAD)*S;}};
const Kind EAN{95,12,eanParity,false},UPCE{51,6,upceParity,true};
const int TOTAL=(N+2*PAD)*S,WIN=14+2*PAD*S+4;
struct Path{float e;signed char d[12];int g;float tail[WIN];};
struct Result{float e=9,second=9;char code[14]={};bool sure=false;float xl=0,xr=0,blur=0;};
struct Fit{float left,right,contrast;};
unsigned char pat[3][10][7];bool ready;
void init(){
 if(ready)return;
 for(int d=0;d<10;d++)for(int i=0;i<7;i++){pat[0][d][i]=Lc[d][i]-'0';pat[2][d][i]=1-pat[0][d][i];}
 for(int d=0;d<10;d++)for(int i=0;i<7;i++)pat[1][d][i]=pat[2][d][6-i];
 ready=true;
}
// How much of a one-module bar reaches a point t modules from its center,
// and from that, the shadow each whole digit throws on the samples around it.
struct Kernel{
 float k[2*(PAD+1)*S];int r; // k[j]: sample j-(PAD+1)*S after the module's first sample
 float digit[3][10][WIN];
 Kernel(float b){
  init();
  const int Z=(PAD+1)*S;float sum=0;
  for(int j=0;j<2*Z;j++){
   float v=0;
   for(int q=0;q<8;q++){
    float t=(j-Z+.5f)/S-.5f+(q+.5f)/8-.5f,a=b/2;
    // blur disc seen from the side, with a softened rim
    for(int i=-1;i<=1;i++){float u=(t+i*.18f)/a;v+=u*u<1?std::sqrt(1-u*u)*(i?1:2):0;}
   }
   k[j]=v;sum+=v;
  }
  for(float&v:k)v*=S/sum;
  r=0;for(int j=0;j<2*Z;j++)if(k[j]>1e-4f)r=std::max(r,j<Z?Z-j:j-Z-S+1);
  r=std::min(r,PAD*S);
  for(int c=0;c<3;c++)for(int d=0;d<10;d++){
   std::fill(digit[c][d],digit[c][d]+WIN,0.f);
   for(int m=0;m<7;m++)if(pat[c][d][m])add(digit[c][d],m,WIN);
  }
 }
 // out[0] is r samples before the start of module 0
 void add(float*out,int m,int n)const{
  for(int j=-r;j<S+r;j++){int o=m*S+r+j;if(o>=0&&o<n)out[o]+=k[j+(PAD+1)*S];}
 }
};
// Writes the 13 digits behind a short code. False if its check digit is wrong.
bool expand(const signed char*d,int check,char*out){
 int v[12]={0,d[0],d[1]};
 if(d[5]<3){v[3]=d[5];v[8]=d[2];v[9]=d[3];v[10]=d[4];}
 else{v[3]=d[2];if(d[5]==3){v[9]=d[3];v[10]=d[4];}
  else{v[4]=d[3];if(d[5]==4)v[10]=d[4];else{v[5]=d[4];v[10]=d[5];}}}
 int sum=0;for(int i=0;i<11;i++)sum+=v[i]*(i%2?1:3);
 if((sum+check)%10)return false;
 v[11]=check;
 if(out){out[0]='0';for(int i=0;i<12;i++)out[i+1]='0'+v[i];out[13]=0;}
 return true;
}
int leading(const Kind&F,int g){int i=0;while(i<9&&F.parity[i]!=g)i++;return i;}
struct Pick{float e;short from;signed char set,d;};
// Digits are added left to right. limit stops hopeless guesses early.
bool decode(const Kind&F,const float*sig,const Kernel&K,int beam,std::vector<Path>&out,float limit=1e9){
 static thread_local std::vector<Path> cur,next;static thread_local std::vector<Pick> picks;
 const int r=K.r;Path z;std::memset(&z,0,sizeof z);
 // tail[0] is sample done: r samples before the next digit
 int m=PAD+3,done=m*S-r;
 {float t[(PAD+3)*S+2*PAD*S+8]={};int off=PAD*S-r; // t[0] is sample off
  K.add(t,0,PAD*S+3*S+2*r-off);K.add(t,2,3*S+2*r);
  for(int s=0;s<done;s++){float v=s>=off?t[s-off]:0;v-=sig[s];z.e+=v*v;}
  for(int i=0;i<2*r&&done+i-off<int(sizeof t/sizeof*t);i++)z.tail[i]=t[done+i-off];}
 cur.assign(1,z);
 for(int k=0;k<F.digits;k++){
  if(k==6){ // the center guard, 01010
   float g[WIN]={};K.add(g,1,WIN);K.add(g,3,WIN);
   for(auto&p:cur){
    for(int i=0;i<2*r+5*S;i++)p.tail[i]+=g[i];
    for(int i=0;i<5*S;i++){float v=p.tail[i]-sig[done+i];p.e+=v*v;}
    std::memmove(p.tail,p.tail+5*S,(WIN-5*S)*sizeof(float));std::fill(p.tail+WIN-5*S,p.tail+WIN,0.f);
   }
   m+=5;done+=5*S;
  }
  picks.clear();
  for(size_t c=0;c<cur.size();c++){
   auto&p=cur[c];
   if(p.e>limit)continue;
   float diff[7*S];for(int i=0;i<7*S;i++)diff[i]=p.tail[i]-sig[done+i];
   for(int set=k<6?0:2;set<(k<6?2:3);set++){
    if(k<6){int g=p.g*2+set;bool ok=false;for(int i=0;i<10;i++)ok|=(F.parity[i]>>(5-k))==g;if(!ok)continue;}
    int lo=0,hi=10;
    if(k==11){ // the last digit is fixed by the others
     int s=leading(F,p.g);for(int i=0;i<11;i++)s+=p.d[i]*(i%2?1:3);
     lo=(10-s%10)%10;hi=lo+1;
    }
    for(int d=lo;d<hi;d++){
     if(F.upce&&k==5){signed char all[6];std::memcpy(all,p.d,6);all[5]=d;if(!expand(all,leading(F,p.g*2+set),nullptr))continue;}
     const float*q=K.digit[set][d];float e=0;
     for(int i=0;i<7*S;i++){float v=diff[i]+q[i];e+=v*v;}
     picks.push_back({p.e+e,short(c),(signed char)set,(signed char)d});
    }
   }
  }
  int keep=std::min<int>(beam,picks.size());if(!keep)return false;
  std::partial_sort(picks.begin(),picks.begin()+keep,picks.end(),[](const Pick&a,const Pick&b){return a.e<b.e;});
  next.resize(keep);
  for(int i=0;i<keep;i++){
   Path&n=next[i];n=cur[picks[i].from];n.e=picks[i].e;n.d[k]=picks[i].d;if(k<6)n.g=n.g*2+picks[i].set;
   const float*q=K.digit[(int)picks[i].set][(int)picks[i].d];
   for(int j=0;j<2*r;j++)n.tail[j]=n.tail[j+7*S]+q[j+7*S];
   std::fill(n.tail+2*r,n.tail+WIN,0.f);
  }
  cur.swap(next);done+=7*S;m+=7;
 }
 float g[WIN]={};
 if(F.upce)for(int i:{1,3,5})K.add(g,i,WIN);else for(int i:{0,2})K.add(g,i,WIN);
 for(auto&p:cur)for(int i=0;done+i<F.total();i++){float v=(i<WIN?p.tail[i]+g[i]:0)-sig[done+i];p.e+=v*v;}
 std::sort(cur.begin(),cur.end(),[](const Path&a,const Path&b){return a.e<b.e;});
 out=cur;return out[0].e<=limit;
}
// The full brightness pattern for one guess.
void render(const Kind&F,const Path&p,const Kernel&K,float*v){
 static thread_local float t[TOTAL+64];std::fill(t,t+TOTAL+64,0.f);
 auto bar=[&](int m){K.add(t,m+PAD,TOTAL+64);};
 if(F.upce)for(int m:{0,2,46,48,50})bar(m);else for(int m:{0,2,46,48,92,94})bar(m);
 for(int k=0;k<F.digits;k++){int c=k<6?(p.g>>(5-k)&1):2,at=k<6?3+7*k:50+7*(k-6);for(int i=0;i<7;i++)if(pat[c][(int)p.d[k]][i])bar(at+i);}
 for(int s=0;s<TOTAL;s++)v[s]=t[s+K.r];
}
void sample(const Kind&F,const float*p,int w,float xl,float xr,const Fit&f,float*sig){
 float mod=(xr-xl)/F.modules;
 for(int s=0;s<F.total();s++){
  float t=(s+.5f)/S-PAD,x=std::min(std::max(xl+t*mod-.5f,0.f),w-1.01f);int i=x;
  float v=p[i]+(p[i+1]-p[i])*(x-i),white=f.left+(f.right-f.left)*t/F.modules;
  sig[s]=(white-v)/f.contrast;
 }
}
// Improve brightness and contrast from the best guess (least squares, 3 unknowns).
void refit(const Kind&F,const Path&p,const float*sig,const Kernel&K,Fit&f){
 double A[3][4]={};
 float pred[TOTAL];render(F,p,K,pred);
 for(int s=0;s<F.total();s++){
  float v=pred[s],t=((s+.5f)/S-PAD)/F.modules;
  double r[4]={1-t,t,v,sig[s]};
  for(int i=0;i<3;i++)for(int j=0;j<4;j++)A[i][j]+=r[i]*r[j];
 }
 for(int i=0;i<3;i++){if(std::fabs(A[i][i])<1e-9)return;for(int j=0;j<3;j++)if(i!=j){double q=A[j][i]/A[i][i];for(int k=i;k<4;k++)A[j][k]-=q*A[i][k];}}
 double a=A[0][3]/A[0][0],b=A[1][3]/A[1][1],c=A[2][3]/A[2][2];
 if(c<.4||c>2.5)return;
 f.left-=a*f.contrast;f.right-=b*f.contrast;f.contrast*=c;
}
struct Trial{float e,xl,xr,b;Fit f;};
Result fit(const Kind&F,const float*p,int w,float xl,float xr,Fit f0){
 init();Result best;std::vector<Path> out;std::vector<Trial> tr;float sig[TOTAL];
 const size_t KEEP=5;float mod=(xr-xl)/F.modules,limit=1e9;
 auto better=[](const Trial&a,const Trial&b){return a.e<b.e;};
 for(float b:{2.5f,1.8f,3.2f,1.f,3.9f,4.6f}){
  Kernel K(b);
  for(int i=-2;i<=3;i++)for(int j=-2;j<=3;j++){
   Trial t{0,xl+i*.45f*mod,xr-j*.45f*mod,b,f0};
   sample(F,p,w,t.xl,t.xr,t.f,sig);
   if(!decode(F,sig,K,3,out,limit))continue;
   t.e=out[0].e;tr.push_back(t);
   std::sort(tr.begin(),tr.end(),better);
   if(tr.size()>=KEEP){tr.resize(KEEP);limit=tr.back().e;}
  }
 }
 for(Trial t:tr){
  float step=.25f*mod,db=.35f;t.e=1e9;
  for(int round=0;round<4;round++){
   Trial base=t;
   for(int m=0;m<7;m++){
    Trial n=base;
    if(m==0&&round)continue;
    if(m==1)n.xl-=step;
    if(m==2)n.xl+=step;
    if(m==3)n.xr-=step;
    if(m==4)n.xr+=step;
    if(m==5)n.b=std::max(.6f,n.b-db);
    if(m==6)n.b=std::min(5.6f,n.b+db);
    Kernel K(n.b);
    sample(F,p,w,n.xl,n.xr,n.f,sig);if(!decode(F,sig,K,6,out))continue;
    refit(F,out[0],sig,K,n.f);sample(F,p,w,n.xl,n.xr,n.f,sig);
    if(!decode(F,sig,K,12,out,t.e))continue;
    n.e=out[0].e;t=n;
   }
   step*=.6f;db*=.6f;
   // Give up on starting points that are clearly not converging.
   if(best.e<1&&std::sqrt(t.e/F.total())>best.e*2)break;
  }
  Kernel K(t.b);sample(F,p,w,t.xl,t.xr,t.f,sig);if(!decode(F,sig,K,64,out))continue;
  float rms=std::sqrt(out[0].e/F.total());
  if(rms<best.e){
   best.e=rms;best.second=out.size()>1?std::sqrt(out[1].e/F.total()):9;
   if(F.upce)expand(out[0].d,leading(F,out[0].g),best.code);
   else{best.code[0]='0'+leading(F,out[0].g);for(int i=0;i<12;i++)best.code[i+1]='0'+out[0].d[i];}
   best.xl=t.xl;best.xr=t.xr;best.blur=t.b;
  }
 }
 return best;
}
struct Edge{int x,run;float white;};
// White margins bound the bars. Collect likely ones on one side of the middle.
void margins(const float*p,int w,int from,int dir,std::vector<Edge>&out){
 int n=dir>0?w-from:from+1;out.clear();
 std::vector<float> hi(w),lo(w);
 const int R=std::max(12,w/12);
 // Compare with the bars toward the middle only: packaging outside the label
 // can be brighter than its white margin.
 for(int k=0;k<n;k++){int i=from+dir*k;float a=p[i],b=p[i];for(int j=1;j<=R;j+=2){int x=i-dir*j;if(x<0||x>=w)break;a=std::max(a,p[x]);b=std::min(b,p[x]);}hi[i]=a;lo[i]=b;}
 int run=0,start=0;float sum=0;const int EDGE=16;
 for(int k=0;k<=n;k++){
  int x=from+dir*k;
  bool white=k<n&&hi[x]-lo[x]>0&&p[x]>hi[x]-.22f*(hi[x]-lo[x]);
  if(white){if(!run){start=x;sum=0;}run++;if(run<=EDGE)sum+=p[x];}
  else{if(run>=4)out.push_back({start,run,sum/std::min(run,EDGE)});run=0;}
 }
 // Longest first, but always keep the two nearest long enough to be a margin.
 std::vector<Edge> near;
 for(auto&e:out)if(e.run>=6&&std::abs(e.x-from)>30&&near.size()<2)near.push_back(e);
 std::sort(out.begin(),out.end(),[](const Edge&a,const Edge&b){return a.run>b.run;});
 if(out.size()>3)out.resize(3);
 for(auto&e:near){bool have=false;for(auto&o:out)have|=o.x==e.x;if(!have)out.push_back(e);}
}
Result read(const float*p,int w){
 std::vector<Edge> l,r;margins(p,w,w/2,-1,l);margins(p,w,w/2,1,r);
 // A match must be close, and clearly better than the runner-up. Short codes
 // hold less to compare, so they have to pass a stricter test.
 for(const Kind*F:{&EAN,&UPCE}){
  Result best;
  for(auto&a:l)for(auto&b:r){
   float width=b.x-a.x;
   if(width<1.2f*F->modules||width>8*F->modules)continue;
   float quiet=width*3.3f/F->modules;
   if(a.run<quiet||b.run<quiet)continue;
   float mean=0,white=(a.white+b.white)/2;int n=0;
   for(int x=a.x;x<=b.x;x++){mean+=p[x];n++;}
   float c=(white-mean/n)*2.1f;
   if(c<white*.12f)continue;
   Result q=fit(*F,p,w,a.x,b.x,{a.white,b.white,c});
   if(q.e<best.e)best=q;
   if(best.e<.08f&&best.e<.7f*best.second)break;
  }
  best.sure=F->upce?best.e<.075f&&best.e<.72f*best.second&&best.blur<4.2f:best.e<.11f&&best.e<.86f*best.second;
  if(best.sure)return best;
 }
 return Result();
}
}
// Returns 1 and the 13 digits, or 0. info: error, runner-up error, left, right, blur.
extern "C" int readBlurry(const float*p,int w,char*code,float*info){
 auto r=blurry::read(p,w);std::memcpy(code,r.code,14);
 info[0]=r.e;info[1]=r.second;info[2]=r.xl;info[3]=r.xr;info[4]=r.blur;return r.sure;
}
