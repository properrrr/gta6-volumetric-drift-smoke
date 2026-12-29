// Offline scene benchmark with image export and GPU timings.
#include "renderer.hpp"
#include <d3d12sdklayers.h>
#include <dxgi1_6.h>
#include <cstdio>
#include <fstream>
using namespace fumee;
#define HR(x) do{HRESULT h_=(x);if(FAILED(h_)){printf("FAIL %s 0x%08X\n",#x,(unsigned)h_);return 1;}}while(0)
static uint16_t half(float f){uint32_t x;memcpy(&x,&f,4);int e=int((x>>23)&255)-112;uint32_t m=(x>>13)&1023;if(e<=0)return 0;if(e>30)return 31743;return uint16_t(((x>>16)&0x8000)|(e<<10)|m);}
static float unhalf(uint16_t h){int e=(h>>10)&31;float m=(h&1023)/1024.f;float v=e?std::ldexp(1+m,e-15):std::ldexp(m,-14);return h&0x8000?-v:v;}
int main(int ac,char**av){
 std::string mode=ac>1?av[1]:"drift";int W=ac>2?atoi(av[2]):1720,H=ac>3?atoi(av[3]):720;int apresDlss=ac>4&&av[4][0]=='a';
 ComPtr<ID3D12Debug1> dbg;if(!getenv("FAST")&&SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&dbg))))dbg->EnableDebugLayer();
 ComPtr<IDXGIFactory6> fa;HR(CreateDXGIFactory1(IID_PPV_ARGS(&fa)));ComPtr<IDXGIAdapter1> ad;HR(fa->EnumAdapterByGpuPreference(0,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,IID_PPV_ARGS(&ad)));
 ComPtr<ID3D12Device> dev;HR(D3D12CreateDevice(ad.Get(),D3D_FEATURE_LEVEL_12_0,IID_PPV_ARGS(&dev)));DXGI_ADAPTER_DESC1 d1;ad->GetDesc1(&d1);
 printf("GPU %ls, validation layer %s\n",d1.Description,dbg?"yes":"no");
 ComPtr<ID3D12CommandQueue> q;D3D12_COMMAND_QUEUE_DESC qd{D3D12_COMMAND_LIST_TYPE_DIRECT};HR(dev->CreateCommandQueue(&qd,IID_PPV_ARGS(&q)));
 ComPtr<ID3D12CommandAllocator> al;HR(dev->CreateCommandAllocator(qd.Type,IID_PPV_ARGS(&al)));ComPtr<ID3D12GraphicsCommandList> l;HR(dev->CreateCommandList(0,qd.Type,al.Get(),nullptr,IID_PPV_ARGS(&l)));
 ComPtr<ID3D12Fence> fe;HR(dev->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fe)));UINT64 fv=0;HANDLE ev=CreateEvent(0,0,0,0);
 auto run=[&]{l->Close();ID3D12CommandList*ls[]={l.Get()};q->ExecuteCommandLists(1,ls);q->Signal(fe.Get(),++fv);fe->SetEventOnCompletion(fv,ev);WaitForSingleObject(ev,INFINITE);al->Reset();l->Reset(al.Get(),nullptr);};
 auto mk=[&](D3D12_HEAP_TYPE ht,D3D12_RESOURCE_DIMENSION dim,UINT64 w,UINT h,DXGI_FORMAT f,D3D12_RESOURCE_FLAGS fl,D3D12_RESOURCE_STATES s){ComPtr<ID3D12Resource> r;D3D12_HEAP_PROPERTIES hp{ht};D3D12_RESOURCE_DESC rd{};rd.Dimension=dim;rd.Width=w;rd.Height=h;rd.DepthOrArraySize=rd.MipLevels=1;rd.Format=f;rd.SampleDesc.Count=1;rd.Flags=fl;if(dim==D3D12_RESOURCE_DIMENSION_BUFFER)rd.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;if(FAILED(dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&rd,s,nullptr,IID_PPV_ARGS(&r))))printf("FAIL resource\n");return r;};
 auto T2=D3D12_RESOURCE_DIMENSION_TEXTURE2D,BU=D3D12_RESOURCE_DIMENSION_BUFFER;const auto CF=DXGI_FORMAT_R16G16B16A16_FLOAT;
 auto col=mk(D3D12_HEAP_TYPE_DEFAULT,T2,W,H,CF,D3D12_RESOURCE_FLAG_NONE,D3D12_RESOURCE_STATE_COPY_DEST);auto dep=mk(D3D12_HEAP_TYPE_DEFAULT,T2,W,H,DXGI_FORMAT_R32_TYPELESS,D3D12_RESOURCE_FLAG_NONE,D3D12_RESOURCE_STATE_COPY_DEST);
 auto out=mk(D3D12_HEAP_TYPE_DEFAULT,T2,W,H,CF,D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
 UINT pc=(W*8+255)&~255u,pd=(W*4+255)&~255u;auto up=mk(D3D12_HEAP_TYPE_UPLOAD,BU,UINT64(pc+pd)*H+512,1,DXGI_FORMAT_UNKNOWN,D3D12_RESOURCE_FLAG_NONE,D3D12_RESOURCE_STATE_GENERIC_READ);auto rb=mk(D3D12_HEAP_TYPE_READBACK,BU,UINT64(pc)*H,1,DXGI_FORMAT_UNKNOWN,D3D12_RESOURCE_FLAG_NONE,D3D12_RESOURCE_STATE_COPY_DEST);
 uint8_t*um;up->Map(0,nullptr,(void**)&um);ComPtr<ID3D12QueryHeap> qh;D3D12_QUERY_HEAP_DESC hq{D3D12_QUERY_HEAP_TYPE_TIMESTAMP,2,0};dev->CreateQueryHeap(&hq,IID_PPV_ARGS(&qh));auto qr=mk(D3D12_HEAP_TYPE_READBACK,BU,256,1,DXGI_FORMAT_UNKNOWN,D3D12_RESOURCE_FLAG_NONE,D3D12_RESOURCE_STATE_COPY_DEST);UINT64 fr;q->GetTimestampFrequency(&fr);
 Moteur mo;if(!mo.init(dev.Get())){printf("FAIL init %s\n",mo.erreur.c_str());return 1;}
 bool nuit=mode=="night";float lum=nuit?.02f:1.f;const V base{6200,-3100,12}; // Use realistic world coordinates.
 V p=base;float cap=0;const float dt=1/60.f;double som=0,mx=0;int nb=0;int total=mode=="burn"||mode=="tire"?300:420;
 Scene s;s.valide=true;s.autres.resize(1);
 auto clamp01=[](float x){return std::clamp(x,0.f,1.f);};
 for(int n=0;n<total;n++){float tt=n*dt;V vit;float angle=0,g=0;
  if(mode=="burn"||mode=="tire"){vit={0,0,0};g=1;cap=0;}
  else if(mode=="circle"||mode=="slide"){float R=6.5f,v=7.5f;cap=tt*v/R;vit={-std::sin(cap)*v,std::cos(cap)*v,0};angle=.7f;g=tt<6.f?1.f:0.f;}
  else if(mode=="straight"){vit={0,18,0};}
  else{float R=22,v=13;cap=tt*v/R;vit={-std::sin(cap)*v,std::cos(cap)*v,0};angle=.62f;g=tt<5.f?1.f:0.f;}
  p=p+vit*dt;float a=cap+angle;V av{-std::sin(a),std::cos(a),0},dr{std::cos(a),std::sin(a),0};
  s.dt=dt;s.sol=base.z;s.moi={{p.x,p.y,base.z+.75f},dr,av,vit,.86f,2.15f,.5f};float wx[4]={-.8f,.8f,-.8f,.8f},wy[4]={1.35f,1.35f,-1.35f,-1.35f};
  for(int k=0;k<4;k++){V w=p+dr*wx[k]+av*wy[k];s.roue[k]={w.x,w.y,base.z+.22f};s.glisse[k]=k>1?g:0;}
  Voiture&o=s.autres[0];float tr=mode=="traffic"?(tt-3.2f)*14:1000;V od{0,1,0};o={{base.x-6,base.y+tr+10,base.z+.75f},{1,0,0},od,od*14.f,.95f,2.3f,.65f};
  if(mode=="circle"||mode=="slide")o={{base.x-6.5f,base.y,base.z+.75f},{0,-1,0},{1,0,0},{0,0,0},.95f,2.3f,.65f}; // Parked vehicle at the center.
  Camera cam;V vise=p+av*-2.5f+V{0,0,.8f},dcam=mode=="burn"?V{-.8f,-.6f,0}:av*-.75f+dr*-.65f;cam.pos=p+dcam*(mode=="burn"?9.f:12.f);cam.pos.z=base.z+3.4f;if(mode=="slide"){V g=s.roue[2],h=s.roue[3];bool dr2=getenv("RIGHT")!=nullptr;V w2=dr2?h:g;vise=w2+V{0,0,.2f};cam.pos=w2+dr*(dr2?2.6f:-2.6f)+av*-2.2f+V{0,0,3.2f};}
  if(mode=="circle"){vise=base+V{-6.5f,1,.5f};cam.pos=base+V{-6.5f,-14,6.f};}if(mode=="tire"){vise=p+V{-.6f,-1.6f,.45f};cam.pos=p+(getenv("ANGLE")?V{-2.6f,-4.2f,1.0f}:V{-3.9f,-1.5f,.8f});}if(mode=="traffic"){vise=base+V{-6,8,1};cam.pos=base+V{8,-3,4};}
  V f=vise-cam.pos;f=f*(1/len(f));cam.avant=f;cam.droite=cross(f,V{0,0,1});cam.droite=cam.droite*(1/len(cam.droite));cam.haut=cross(cam.droite,f);cam.py=1/std::tan(.42f);cam.px=cam.py*H/W;float ne=.1f,fa2=5000;cam.b=-ne/(fa2-ne);cam.a=ne*fa2/(fa2-ne);
  bool img=(n%60==59)||n==0||n==29||n==89||(mode=="tire"&&n>=119&&n<=140&&n%7==0)||(mode=="slide"&&n>=150&&n<=300&&n%50==0);
  if(img||true){ // Synthetic road and boxes. Skip alternate lines without image export.
   if(img)for(int y=0;y<H;y++){auto*pc_=(uint16_t*)(um+size_t(y)*pc);auto*pz=(float*)(um+size_t(pc)*H+size_t(y)*pd);for(int x=0;x<W;x++){float ux=((x+.5f)/W-.5f)/(.5f*cam.px),uy=(.5f-(y+.5f)/H)/(.5f*cam.py);V r=f+cam.droite*ux+cam.haut*uy;
    float z=1e9f;V c{.35f*lum,.5f*lum,.8f*lum};if(r.z<0){float tz=(base.z-cam.pos.z)/r.z;if(tz<900){z=tz;V w=cam.pos+r*tz;float da=std::fmod(std::abs(w.y),6.f)<3&&std::abs(w.x-base.x+3)<.08f?.6f:.13f;da*=.93f+.07f*std::sin(w.x*9)*std::sin(w.y*7);c={da*lum,da*lum,da*1.03f*lum};}}
    auto bo=[&](const Voiture&vo,V co,bool arc=false){V o2=cam.pos-vo.centre;float lo=0,hi=1e9f;V ax[3]={vo.droite,vo.avant,{0,0,1}};float de[3]={vo.demiLarg,vo.demiLong,.5f};int fc=0;for(int i=0;i<3;i++){float a0=dot(o2,ax[i]),b0=dot(r,ax[i]);if(std::abs(b0)<1e-6f){if(std::abs(a0)>de[i])return;continue;}float t1=(-de[i]-a0)/b0,t2=(de[i]-a0)/b0;if(t1>t2)std::swap(t1,t2);if(t1>lo){lo=t1;fc=i;}hi=std::min(hi,t2);}if(lo<hi&&lo<z&&lo>0){if(arc&&fc==0){V h=cam.pos+r*lo;for(int k=0;k<4;k++){V e=h-s.roue[k]-V{0,0,.11f};float ey=dot(e,av);if(ey*ey+e.z*e.z<.43f*.43f){float zz=lo+.28f/std::max(.2f,std::abs(dot(r,dr)));V b2=cam.pos+r*zz;if(b2.z>base.z&&zz<z){z=zz;c=V{.015f,.015f,.015f}*lum;}return;}}}z=lo;float k=(fc==2?1.f:fc==1?.6f:.45f)*lum;c=co*k;}};
    {Voiture ca=s.moi;ca.demiLarg=.93f;bo(ca,{.62f,.62f,.64f},true);}bo(o,{.05f,.2f,.6f});
    for(int k=0;k<4;k++){V c0=s.roue[k]+V{0,0,.11f},q=cam.pos-c0;float qx=dot(q,dr),rx=dot(r,dr);V qa=q-dr*qx,ra=r-dr*rx;float A=dot(ra,ra),B=dot(qa,ra),C2=dot(qa,qa)-.33f*.33f,D=B*B-A*C2;if(D<=0)continue;float t0=(-B-std::sqrt(D))/A,t1=(-B+std::sqrt(D))/A,h0=(-.13f-qx)/rx,h1=(.13f-qx)/rx;if(h0>h1)std::swap(h0,h1);float e0=std::max(t0,h0);if(e0<std::min(t1,h1)&&e0>0&&e0<z){z=e0;V pt=qa+ra*e0;bool jante=h0>t0&&len(pt)<.23f;c=(jante?V{.45f,.45f,.47f}:V{.02f,.02f,.022f})*lum;}}
    pc_[x*4]=half(c.x);pc_[x*4+1]=half(c.y);pc_[x*4+2]=half(c.z);pc_[x*4+3]=half(1);pz[x]=z>1e8f?0.f:cam.a/z+cam.b;}}
   if(img){D3D12_TEXTURE_COPY_LOCATION a1{col.Get(),D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX},b1{up.Get(),D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT};b1.PlacedFootprint={0,{CF,(UINT)W,(UINT)H,1,pc}};auto ba=[&](ID3D12Resource*r,D3D12_RESOURCE_STATES x,D3D12_RESOURCE_STATES y){D3D12_RESOURCE_BARRIER b{};b.Transition={r,D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,x,y};l->ResourceBarrier(1,&b);};
    static bool prem=true;if(!prem){ba(col.Get(),D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_COPY_DEST);ba(dep.Get(),D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_COPY_DEST);}prem=false;l->CopyTextureRegion(&a1,0,0,0,&b1,nullptr);
    a1.pResource=dep.Get();b1.PlacedFootprint={UINT64(pc)*H,{DXGI_FORMAT_R32_TYPELESS,(UINT)W,(UINT)H,1,pd}};l->CopyTextureRegion(&a1,0,0,0,&b1,nullptr);ba(col.Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);ba(dep.Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);}}
  bool vis=mo.prepare(s,cam,W,H,apresDlss?DXGI_FORMAT_UNKNOWN:CF);ID3D12Resource*re=nullptr;
  if(vis){l->EndQuery(qh.Get(),D3D12_QUERY_TYPE_TIMESTAMP,0);if(apresDlss)mo.apres(l.Get(),col.Get(),dep.Get(),out.Get(),true);else re=mo.avant(l.Get(),col.Get(),dep.Get(),true);l->EndQuery(qh.Get(),D3D12_QUERY_TYPE_TIMESTAMP,1);l->ResolveQueryData(qh.Get(),D3D12_QUERY_TYPE_TIMESTAMP,0,2,qr.Get(),0);}
  if(img&&re){D3D12_RESOURCE_BARRIER b{};b.Transition={re,0xffffffff,D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,D3D12_RESOURCE_STATE_COPY_SOURCE};l->ResourceBarrier(1,&b);D3D12_TEXTURE_COPY_LOCATION a1{rb.Get(),D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT},b1{re,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX};a1.PlacedFootprint={0,{CF,(UINT)W,(UINT)H,1,pc}};l->CopyTextureRegion(&a1,0,0,0,&b1,nullptr);std::swap(b.Transition.StateBefore,b.Transition.StateAfter);l->ResourceBarrier(1,&b);}
  run();if(vis){UINT64*ts;qr->Map(0,nullptr,(void**)&ts);double ms=(ts[1]-ts[0])*1000./fr;qr->Unmap(0,nullptr);if(n>30){som+=ms;nb++;mx=std::max(mx,ms);}}
  if(img){if(!re){printf("image %d : smoke idle\n",n);continue;}uint16_t*r;rb->Map(0,nullptr,(void**)&r);char nom[128];snprintf(nom,128,"output/%s_%03d.ppm",mode.c_str(),n);std::ofstream o2(nom,std::ios::binary);o2<<"P6\n"<<W<<" "<<H<<"\n255\n";std::vector<uint8_t> li(W*3);bool nan=false;
   for(int y=0;y<H;y++){auto*q2=(uint16_t*)((uint8_t*)r+size_t(y)*pc);for(int x=0;x<W;x++)for(int k=0;k<3;k++){uint16_t hh=q2[x*4+k];if((hh&0x7c00)==0x7c00)nan=true;float v=unhalf(hh)/lum*1.1f;v=v/(1+v*.45f);li[x*3+k]=uint8_t(255*std::pow(clamp01(v),1/2.2f));}o2.write((char*)li.data(),li.size());}rb->Unmap(0,nullptr);printf("image %d%s\n",n,nan?" INVALID VALUE":"");}}
 if(nb)printf("%s %dx%d : GPU %.2f ms average, %.2f worst\n",mode.c_str(),W,H,som/nb,mx);
 ComPtr<ID3D12InfoQueue> iq;if(SUCCEEDED(dev.As(&iq))){UINT64 n=iq->GetNumStoredMessages();int e=0;for(UINT64 i=0;i<n;i++){SIZE_T sz=0;iq->GetMessage(i,nullptr,&sz);std::vector<char> b(sz);auto*m=(D3D12_MESSAGE*)b.data();iq->GetMessage(i,m,&sz);if(m->Severity<=D3D12_MESSAGE_SEVERITY_WARNING){if(e++<8)printf("VALIDATION: %s\n",m->pDescription);}}printf("validation layer reported %d issue(s)\n",e);}
}
