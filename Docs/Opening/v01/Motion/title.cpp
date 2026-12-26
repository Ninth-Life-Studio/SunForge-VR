// SunForge opening. 1080p 60 fps; all internal coordinates are in pixels.
// Rendering is deterministic: there is no per-frame random motion.
#include <iostream>
#include <fstream>
#include <cmath>
#include <algorithm>
#include <vector>
#include <array>
#include <thread>
#include <atomic>
#include <random>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <io.h>
#include <fcntl.h>
using namespace std;
const int W=1920, H=1080, N=W*H;
const float PI=3.14159265f, TAU=2*PI;
struct RGB{
 float r=0,g=0,b=0;
 RGB operator+(RGB p)const{return {r+p.r,g+p.g,b+p.b};}
 RGB operator*(float v)const{return {r*v,g*v,b*v};}
 void operator+=(RGB p){r+=p.r;g+=p.g;b+=p.b;}
};
struct Pixel{unsigned char r,g,b,a; RGB col()const{return {float(r),float(g),float(b)};}};
using Layer=vector<Pixel>;
Layer studio,title,roman,credit;
Layer load(string s){
 Layer l(N);
 ifstream f(s+".rgba",ios::binary);if(!f.read((char*)l.data(),4*N)){cerr<<"Missing plane "<<s<<"\n";exit(2);}
 return l;
}
float sat(float v){return max(0.f,min(v,1.f));}
float ease(float v){v=sat(v);return v*v*(3-2*v);}
float s(float a,float b,float x){return ease((x-a)/(b-a));}
float mix(float a,float b,float t){return a+(b-a)*t;}
float sq(float x){return x*x;}
float bell(float v){float b=1+v*v*.25f;return 1/(b*b*b*b);}
float fast(float x){return 1/(1+x*x);}
mt19937 rng(271408);
float rnd(){return (rng()>>8)*(1.f/16777216.f);}
float cells[512*512];
float noise(float x,float y){
 x+=4096;y+=4096;int i=int(x),j=int(y);
 float fx=ease(x-i),fy=ease(y-j);
 int a=i&511,b=(i+1)&511,p=(j&511)<<9,q=((j+1)&511)<<9;
 return mix(mix(cells[p+a],cells[p+b],fx),mix(cells[q+a],cells[q+b],fx),fy);
}
float fbm(float x,float y){
 return noise(x,y)*.52f+noise(2.12f*x+28,2.23f*y)*.25f+noise(4.54f*x,4.21f*y-76)*.14f+noise(8.8f*x+15,8.9f*y)*.065f+noise(18.7f*x-50,18.3f*y)*.025f;
}
struct Ink {int i;float appear,depart,pre,shade,rand,edge;};
struct Cinder {float x,y,start,life,vx,vy,wind,spin,phase,sz,depth,heat; int type;};
vector<Ink> ink;
vector<Cinder> dust;
struct HaloPt {int i;float r,a,main,wire,glow,ash;};
vector<HaloPt> halo;
const float ax=960,ay=501,rad=300;
RGB metal{255,190,97}, pale{255,226,162}, red{235,75,15};
void setup(){
 studio=load("studio");title=load("title");roman=load("roman");credit=load("credits");
 for(auto&v:cells)v=rnd();
 for(int y=130;y<=868;++y)for(int x=592;x<=1328;++x){
   float X=x-ax,Y=y-ay, r=sqrtf(X*X+Y*Y),a=atan2f(Y,X);
   if(r<198||r>367) continue;
   float d=r-rad,hue=fbm(x*.032f,y*.032f);
   // A broken, engraved bronze annulus. Nine radial stations, one for each pillar.
   float t=(a+PI*.5f)*9/TAU;
   float tick=fabsf(t-round(t))*TAU/9*rad;
   float nick=s(.2f,.48f,hue)*(.55f+.58f*noise(40*a,d));
   float arc=fast((d-1.5f*(hue-.5f))/.94f)*nick+fast((d+4.1f)/.52f)*.34f;
   arc+=.16f*fast((d+10.f)/.9f)*s(.3f,.5f,noise(10*a,7));
   float wire=fast((d-12)/.67f)*(.36f+.2f*cosf(t*TAU))*s(6,14,tick);
   wire+=.38f*fast((d-16)/.58f)*s(6,13,tick)*s(58,8,tick);
   float gem=s(1.25f,.82f,tick/3.3f+abs(d-12)/7.3f);
   wire+=gem+fast(tick/.65f)*s(31,17,d)*s(-1,9,d)*.74f;
   wire+=s(65,30,tick)*.42f*fast(tick/.66f)*s(-11,-6,d)*s(3,1,d);
   float attenuation=(1-.97f*s(.54f,.82f,Y/r))*(.8f+.25f*s(.08f,.9f,hue));
   halo.push_back({y*W+x,r,a,arc*attenuation,wire*attenuation,(fast(d/11)*.22f+fast(d/3)*.33f)*attenuation,hue});
 }
 for(int y=280;y<700;y++)for(int x=341;x<1570;x++){
   int i=y*W+x; Pixel p=title[i];if(p.a<3)continue;
   float u=(x-384)/1150.f,v=(y-488)/380.f;
   float rough=fbm(x*.023f,y*.018f)-.5f;
   float micro=rnd()-.5f;
   float sweep=u*.84f-.105f*v+.26f*rough+micro*.045f+.038f*sinf((y+.3f*x)*.036f);
   float on=.34f+sweep+.04f*(1-cosf(8.f*u+v*5));
   float off=2.99f+u*.82f+.31f*(fbm(18+x*.013f,y*.023f)-.5f)-.095f*v+.125f*micro+.037f*sinf(.06f*y+u*15);
   float edge=s(-.1f,1.f,1-(title[i-2].a+title[i+2].a+title[i-2*W].a+title[i+2*W].a)/1020.f);
   float glint=1.61f+sweep*.99f+.07f*v;
   ink.push_back({i,on,off,glint,rough,micro,edge});
   if(p.a<85) continue;
   // Birth and ejection positions follow the lettering down to individual bristles.
   if(rnd()<.093f){
     float size=.36f+1.34f*powf(rnd(),5.f);
     dust.push_back({float(x),float(y),off-.04f,.32f+rnd()*.84f,34+168*rnd(),-75+125*rnd(),188+380*rnd(),2+6*rnd(),rnd()*TAU,size,rnd(),rnd(),1});
   }
   if(rnd()<.014f)
     dust.push_back({float(x),float(y),on-.015f,.24f+.77f*rnd(),15+140*rnd(),-26-114*rnd(),51+88*rnd(),1+4*rnd(),rnd()*TAU,.42f+1.12f*powf(rnd(),3),rnd(),rnd(),2});
 }
 // Fragments from a forging blow on the first stroke.
 for(int i=0;i<490;++i){
   float angle=-PI*.60f+2.9f*rnd(),speed=65+powf(rnd(),2.f)*810;
   dust.push_back({432+29*rnd(),504+20*rnd(),.295f+rnd()*.067f,.28f+1.06f*rnd(),cosf(angle)*speed,sinf(angle)*speed-68,26*rnd(),rnd()*6,rnd()*TAU,.52f+rnd()*1.21f,rnd(),rnd(),3});
 }
 // Sparse drifting furnace motes, carried away under the credits.
 for(int i=0;i<1150;i++){
   float z=rnd(),h=rnd(),size=.45f+1.25f*sq(z);
   if(h<.05f)size+=1.5f+2*rnd();
   dust.push_back({55+rnd()*1670,373+rnd()*694,-1.5f+8.6f*rnd(),1.48f+2.7f*rnd(),14+49*z,-18-65*z,6+16*rnd(),1.3f+1.9f*rnd(),rnd()*TAU,size,z,h,4});
 }
}
struct Scene{
 vector<RGB> a;
 Scene():a(N){}
 void blot(float x,float y,float r,RGB col){
   if(x<-20||x>=W+20||y<-20||y>=H+20)return;
   r=max(.72f,r);float q=r*1.6f;
   float k=1/(q*q);
   int xmin=max(0,(int)(x-q)), xmax=min(W-1,(int)(x+q));
   for(int yy=max(0,(int)(y-q));yy<=min(H-1,(int)(y+q));++yy){
     float Y=1-sq(yy-y)*k;if(Y<=0)continue;
     for(int xx=xmin;xx<=xmax;xx++){
       float f=Y-sq(xx-x)*k;if(f>0)a[yy*W+xx]+=col*(f*f);
     }
   }
 }
 void trail(float x,float y,float u,float v,float size,RGB c){
   float d=sqrtf(sq(u-x)+sq(v-y)); int n=min(46,1+(int)(d/(.31f+size*.65f)));
   float scale=n==1?1.f:.62f;
   for(int j=0;j<n;j++){
     float t=j/float(n);
     blot(mix(x,u,t),mix(y,v,t),size*(1-.52f*t),c*(scale*(1.f-.78f*t)));
   }
 }
 void layer(const Layer& p,int x0,int x1,int y0,int y1,float gain){
   if(gain<=0)return;
   for(int y=y0;y<y1;y++)for(int j=y*W+x0;j<y*W+x1;j++)
     if(p[j].a>0)a[j]+=p[j].col()*(p[j].a*(gain/255));
 }
 void light(float x,float y,RGB color,float sx,float sy){
    if(sx<.1f||sy<.1f||color.r<.01f)return;
    int x0=max(0,int(x-4.2f*sx)),x1=min(W,int(x+4.2f*sx)+1);
    for(int yy=max(0,int(y-4.2f*sy));yy<min(H,int(y+4.2f*sy)+1);++yy){
      RGB c=color*bell((yy-y)/sy);
      for(int i=x0;i<x1;i++)a[yy*W+i]+=c*bell((i-x)/sx);
    }
 }
 void flare(float x,float y,float v,float k){
   if(v<=.002f)return;
   light(x,y,RGB{114,34,6}*v,129*k,100*k);
   light(x,y,RGB{246,123,24}*v,36*k,32*k);
   light(x,y,RGB{209,140,32}*v,150*k,1.65f);
   light(x,y,RGB{240,187,65}*v,1.1f,42*k);
   light(x,y,RGB{420,324,214}*v,11*k,8*k);
   light(x,y,RGB{542,488,428}*v,5.5f,3.6f);
 }

 void air(float t,float gain,float late){
   // Advect two scales of smoke in a warm updraft. Interpolate a 1/4 grid.
   float grid[271][481]={};
   float drift=t*12;
   for(int y=0;y<=270;y++)for(int x=0;x<=480;x++){
     float X=x*4-960.f,Y=y*4-530.f;
     float u=(X-drift*2)*.0033f,v=(Y+drift*2.5f)*.0051f;
     float n=fbm(u,v),m=fbm(u+3.4f*n+12.57f,v+n-t*.09f);
     float air=fbm(u+4*m,v+3.5f*m);
     float shape=bell(X/665)*bell(Y/285);
     float plume=shape*(.03f+2.3f*sq(sat(air-.22f)))*(.25f+1.1f*n);
     float behind=shape*(.11f+.28f*m);
     grid[y][x]=(plume+behind)*gain+late*.35f*plume;
   }
   for(int y=0;y<H;y++){
     float vy=(y%4)*.25f;
     for(int x=0;x<W;x++){
       int xx=x/4,yy=y/4;float vx=(x%4)*.25f;
       float b=mix(mix(grid[yy][xx],grid[yy][xx+1],vx),mix(grid[yy+1][xx],grid[yy+1][xx+1],vx),vy);
       a[y*W+x]+=RGB{39,16.8f,7.7f}*b;
     }
   }
 }
 void ring(float t){
   float gate=s(.36f,1.6f,t)*s(3.67f,2.85f,t);
   if(gate<=0)return;
   for(auto &p:halo){
     // The two arcs are drawn away from the strike, one along each edge.
     float u=1-abs(p.a)/PI,d=p.r-rad;
     float age=t-.5f-u*1.08f+.081f*(p.ash-.4f);
     float fade=s(-.09f,.17f,age)*s(3.13f+.36f*u,2.86f+.36f*u,t);
     if(fade<=0)continue;
     float gleam=bell((age-.1f)/.13f);
     float ripple=fbm(15*p.a-t*.98f+d*.024f,10+d*.095f-t*.76f);
     float arc=p.main*(.51f+.5f*ripple)+p.wire*.55f;
     float val=fade*gate;
     float corona=fast(d/(2+18*ripple*ripple))*(.58f+.42f*ripple)*p.glow;
     RGB c=RGB{239,166,79}*(arc*val*(.74f+1.4f*gleam))+
       RGB{237,91,21}*(val*(corona*1.9f+p.glow*.9f)*(1+gleam*3));
     a[p.i]+=c;
   }
   for(int j:{-1,1}){
     float a=PI*sat((t-.6f)/1.08f);
     light(ax-rad*cosf(a),ay+rad*sinf(a)*j,RGB{86,37,8}*(gate*s(1.8f,1.51f,t)),34,32);
   }
   light(960,189,RGB{215,110,25}*(gate*(.38f+.45f*bell((t-1.36f)/.35f))),13,13);
   light(960,189,pale*(.57f*gate),1.3f,23);
 }
 void gold(float t){
   if(t<.09f||t>4.23f)return;
   for(auto &k:ink){
     float age=t-k.appear,left=k.depart-t;
     if(age<-.19f ||left<-.11f)continue;
     int i=k.i;Pixel p=title[i];
     float load=s(-.057f,.093f,age)*s(-.055f,.11f,left);
     float scan=bell((age-.007f)/.049f);
     float out=bell((left-.036f)/.075f);
     float gleam=bell((t-k.pre)/.135f);
     float fill=s(-.04f,.315f,age)*s(.038f,.25f,left);
     float bounce=bell((age-.141f)/.149f);
     float relief=.97f+.19f*k.shade+.087f*k.rand+.035f*k.edge;
     RGB shade{.78f*p.r,.48f*p.g,.18f*p.b};
     RGB form=p.col()*(.95f*relief);
     form.b*=1.08f;
     RGB c=form*fill+shade*(1-fill);
     c+=RGB{130,62,12}*bounce;
     c+=RGB{114,109,69}*(gleam*(.3f+.38f*k.edge+.4f*k.shade+.49f*k.rand));
     c+=RGB{244,169,55}*((.23f+k.edge)*(scan+.45f*out));
     c+=RGB{248,116,37}*((scan+out)*(.7f+k.rand+.45f*k.shade));
     c=c*load+RGB{255,164,32}*(scan*.34f+out*.24f);
     float alpha=p.a/255.f;
     a[i]=a[i]*(1-alpha*load)+c*alpha;
   }
   // Two moving bands of molten air shed soft light beyond the shaped matte.
   float x=380+1290*(t-.34f);
   float k=s(.1f,.37f,t)*s(1.41f,1.15f,t);
   light(x,501,RGB{54,18,1}*k,116,171);
   float xo=389+1370*(t-2.99f);
   light(xo,492,RGB{48,13,3}*(s(2.73f,3.04f,t)*s(3.98f,3.73f,t)),145,165);
   layer(roman,565,1355,716,812,s(.96f,1.64f,t)*s(3.22f,2.86f,t));
   flare(428,512,(bell((t-.302f)/.082f)+.2f*bell((t-.365f)/.19f))*s(.2f,.28f,t),.86f);
   // One coal in the middle horizontal of the last character.
   float rise=s(1.35f,2.32f,t),pulse=.58f+.42f*bell((t-2.42f)/.32f);
   float heat=rise*pulse*s(3.81f,2.74f,t);
   flare(1406,482,heat*1.24f,.79f+.24f*heat);
 }
 void motes(float t,bool solo){
   float fade=solo?s(4.98f,4.32f,t):s(8.65f,7.1f,t);
   for(auto& p:dust){
     float dt=t-p.start; if(dt<=0||dt>=p.life)continue;
     float k=dt/p.life;
     float h=p.phase+dt*p.spin;
     float tw=.86f+.13f*sinf(2.4f*h)+.055f*cosf(4.65f*h);
     float gain=fade*tw;
     float vx,vy,x,y,b=p.sz;
     RGB color;
     if(p.type==1){
       float sw=15+52*p.depth;
       x=p.x+p.vx*dt+.5f*p.wind*dt*dt+sw*.32f*dt*sin(h);
       y=p.y+p.vy*dt-68*dt*dt+sw*dt*cos(h)+17*dt*sinf(p.x*.022f+dt*6);
       vx=p.vx+dt*p.wind;vy=p.vy-136*dt-sw*p.spin*dt*sin(h);
       gain*=s(0,.055f,dt)*s(.98f,.124f,k)*(.24f+.92f*p.depth);b*=1-.46f*k;
       color=RGB{255,104,25}+RGB{55,115,100}*(p.heat*s(.77f,.04f,k));
       if(p.heat<.37f)color=RGB{112,93,78}*(.74f+.33f*cosf(h*4));
     }else if(p.type==2){
       x=p.x+p.vx*dt+.44f*p.wind*dt*dt;y=p.y+p.vy*dt-29*dt*dt+11*dt*cos(h);
       vx=p.vx+p.wind*dt; vy=p.vy-58*dt;
       gain*=s(1,.05f,k)*(.32f+.58f*p.depth);color=metal+RGB{0,35,78}*p.heat;
     }else if(p.type==3){
       float drag=(1-expf(-1.83f*dt))/1.83f;
       x=p.x+p.vx*drag+.5f*p.wind*dt*dt;y=p.y+p.vy*drag+158*dt*dt;
       vx=p.vx*expf(-1.83f*dt);vy=p.vy*expf(-1.83f*dt)+316*dt;
       color=RGB{255,100,30}+RGB{129,146,133}*(1-k);
       gain*=s(1,.01f,k);
     }else{
       x=p.x+dt*p.vx+.5f*p.wind*dt*dt+dt*8*cosf(h);y=p.y+dt*p.vy+dt*7*sinf(h);
       vx=p.vx+p.wind*dt;vy=p.vy;
       gain*=s(.2f,.98f,t)*(.16f+.84f*s(5.32f,3.52f,t))*s(0,.26f,k)*s(1,.63f,k)*(.22f+.6f*p.heat);
       if(b>2)gain*=.24f;
       color=RGB{218,83,20}+RGB{30,75,45}*p.heat;
     }
     if(gain<.016f || x<-15 || x>W+15 || y<-15 || y>H+15)continue;
     float l=p.type==3?.014f:.006f;
     trail(x,y,x-vx*l,y-vy*l,b,color*gain);
     if(b>1.08f&&gain>.18f&&p.heat>.23f)blot(x,y,b*3.8f,red*(gain*.113f));
   }
 }
 void bloom(float g){
   // Highlight pyramid integrated in screen space.
   const int B=480,D=270;
   vector<RGB> lo(B*D),tmp(B*D),out(B*D);
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){
     RGB q=a[y*W+x];
     if(q.r<98)continue;
     float k=s(98,280,q.r);
     lo[(y/4)*B+x/4]+=q*(k/16.f);
   }
   for(int r:{2,6,15}){
     for(int pass=0;pass<2;pass++){
       float f=1.f/(2*r+1);
       for(int y=0;y<D;y++){
         RGB sum;
         for(int x=-r;x<B;x++){
           if(x+r<B)sum+=lo[y*B+x+r];
           if(x>r)sum+=lo[y*B+x-r-1]*-1;
           if(x>=0)tmp[y*B+x]=sum*f;
         }
       }
       for(int x=0;x<B;x++){
         RGB sum;
         for(int y=-r;y<D;y++){
           if(y+r<D)sum+=tmp[(y+r)*B+x];
           if(y>r)sum+=tmp[(y-r-1)*B+x]*-1;
           if(y>=0)lo[y*B+x]=sum*f;
         }
       }
     }
     float gain=g*(r==2?.115f:r==6?.095f:.091f);
     for(int n=0;n<B*D;n++)out[n]+=lo[n]*gain;
   }
   for(int y=2;y<H-4;y++){
     int i=((y-2)/4)*B;
     float v=((y-2)%4)/4.f;
     for(int x=2;x<W-4;x++){
       int j=(x-2)/4+i;float u=((x-2)%4)/4.f;
       RGB c=(out[j]*(1-u)+out[j+1]*u)*(1-v)+(out[j+B]*(1-u)+out[j+B+1]*u)*v;
       a[y*W+x]+=RGB{c.r,.72f*c.g,.41f*c.b};
     }
   }
 }

 void draw(int frame,bool solo,unsigned char* dest){
   std::fill(a.begin(),a.end(),RGB{});
   float T=frame/60.f,t=T-(solo?0.f:2.8f);
   if(!solo && T<2.96f){
     float k=s(.045f,.70f,T)*s(2.96f,2.21f,T);
     layer(studio,600,1320,170,889,k);
   }
   if(t>.03f&&t<8.69f){
     float gate=s(.08f,.79f,t)*s(4.97f,3.33f,t);
     float late=solo?0.f:s(4.15f,5.32f,t)*s(8.67f,7.25f,t);
     air(t,gate,late);
     if(t<4.34f){ring(t);gold(t);}
     motes(t,solo);
     if(t<4.7f)bloom(.79f);
     if(!solo&&t>4.35f){
       float fill=s(4.41f,5.14f,t)*s(8.68f,7.92f,t);
       layer(credit,380,1540,408,690,fill);
       light(960,536,RGB{89,45,5}*fill,8.5f,13);
     }
   }
   auto byte=[](float k){return (unsigned char)max(0.f,min(255.f,k+.5f));};
   for(int j=0;j<N;j++){
     RGB p=a[j];float d=0;
     if(t>.1f&&p.r>1.5f){
       uint32_t seed=uint32_t(j)*1597334677u+uint32_t(frame)*3812015801u;
       seed=(seed^(seed>>14))*0x45d9f3bu;
       d=((int)(seed>>23)-256)*.0044f;
     }
     dest[3*j]=byte(p.r+d);dest[3*j+1]=byte(p.g+d);dest[3*j+2]=byte(p.b+d);
   }
 }
};
int main(int argc,char **argv){
 _setmode(_fileno(stdout),_O_BINARY);
 if(argc<2)return 1;
 setup();
 bool solo=string(argv[1])=="mark";
 int length=solo?300:720;
 vector<int> frames;
 for(int j=2;j<argc;j++)frames.push_back(atoi(argv[j]));
 if(frames.empty())for(int j=0;j<length;j++)frames.push_back(j);
 const int count=min(9,(int)frames.size());
 vector<vector<unsigned char>> results(count,vector<unsigned char>(N*3));
 vector<thread> threads;
 atomic<int> turn{0};
 for(int p=0;p<count;p++)
   threads.emplace_back([&,p]{
     Scene scene;
     for(int i=p;i<frames.size();i+=count){
        scene.draw(frames[i],solo,results[p].data());
        while(turn.load()!=i)this_thread::sleep_for(chrono::milliseconds(1));
        if(fwrite(results[p].data(),1,3*N,stdout)!=3*N)exit(4);
        turn++;
     }
   });
 for(auto&t:threads)t.join();
 return 0;
}
