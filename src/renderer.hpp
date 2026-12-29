// Record compute work into the supplied command list.
// The game provides readable textures. Preserve their states.
#pragma once
#include <windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <array>
#include <vector>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <string>
#include <algorithm>
#include "shaders.h"
namespace fumee {
using Microsoft::WRL::ComPtr;
struct V{float x=0,y=0,z=0;};
inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V a,float s){return{a.x*s,a.y*s,a.z*s};} inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};} inline float len(V a){return std::sqrt(dot(a,a));}
struct F4{float x=0,y=0,z=0,w=0;F4()=default;F4(float a,float b,float c,float d):x(a),y(b),z(c),w(d){}F4(V v,float d=0):x(v.x),y(v.y),z(v.z),w(d){}};
struct Reglages{ // Names shared by the INI and the Cyberpunk simulation.
 float EmissionRate=1.5f,SourceWidth=.85f,SourceLength=.85f,MaturationSeconds=.6f,MovingEmission=1.25f,SourcePulse=.18f,WheelSwirl=1.4f,WheelRadius=.38f,
 WheelSwirlWidth=.3f,WheelWake=1,Buoyancy=1.1f,HeatLifetime=2,UpperStart=.8f,UpperTransition=1.6f,UpperLift=.4f,LowerTurbulence=.55f,
 UpperTurbulence=1.35f,TurbulenceScale=1,MotionSpeed=1,Vorticity=1,LowerHalfLife=4.2f,UpperHalfLife=1.6f,AirDrag=1,WindX=0,
 WindY=0,TrafficStrength=1,SmokeOpacity=1.25f,SmokeBrightness=1,ShadowStrength=1.2f,BillowContrast=1,UpperErosion=.06f,DetailScale=1.05f,
 DetailStrength=1,FarStepScale=1,RenderDistance=80,FineRaySteps=112;};
struct alignas(16) Const{
 F4 P[14],PrevWheel[4],WheelAct,Traffic[24];
 V VolO;float SimDelta;V VolPrev;float SimYaw;V TrailO;float Time;V TrailPrev;float AmbK;V BMin;float TrafficCount;V BMax;float Reset;
 float LowW,LowH,FullW,FullH,DepthA,DepthB,PrevValid,Debug;V LightDir;float SurfaceSoftness;Reglages R;V Tint;float TintSuivi;float BurnJet,AmbGain,Young=.05f,Image=0;F4 Roule,Caisse;};
static_assert(sizeof(Reglages)==36*4);
struct Voiture{V centre,droite,avant,vitesse;float demiLarg=.95f,demiLong=2.3f,demiHaut=.55f;};
struct Scene{ // Game data for one frame.
 bool valide=false;float dt=0;Voiture moi;float sol=0;std::array<V,4> roue{};std::array<float,4> glisse{};std::vector<Voiture> autres;};
struct Camera{V pos,droite,haut,avant;float px=1,py=1;float a=0,b=0;}; // Projection scales px and py. View depth equals a / (depth - b).
struct Options{bool adaptive=false;float resolution=.667f,chauffe=1.8f,courbe=1.25f,veille=20,teinte=.3f,douceur=.16f,jet=6.5f,gain=8.5f,montee=.55f,naissante=.05f,roulement=1,caisse=1;bool debug=false;V lumiere{-.4f,-.3f,.85f};V couleur{1,1,1};};
#include "culling.inl"
struct Moteur{
 bool culled=false;
 enum{VEL,ADV,CURL,FORCED,DIV,PA,PB,MA,MB,PRED,TA,TB,OCC,OCCF,LIGHT,NOISE,LOW,LOWZ,AMB,COPIE,NB};
 enum Pass{Advect,Curl,Confine,Diverge,Clear1,Jacobi,Project,Predict,Transport,TrailStep,OccTrail,OccFine,Noise,Light,Ambient,MarchCS,Compose,ComposeOut,NP};
 ComPtr<ID3D12Device> dev;ComPtr<ID3D12RootSignature> rs;ComPtr<ID3D12PipelineState> pso[NP];
 ComPtr<ID3D12Resource> t[NB];D3D12_RESOURCE_STATES st[NB]{};DXGI_FORMAT fmt[NB]{};
 ComPtr<ID3D12DescriptorHeap> heap,froid;UINT inc=0;static constexpr UINT RING=16,PAR=1536;UINT ring=0,pos=0;
 ComPtr<ID3D12Resource> cb;uint8_t* map=nullptr;std::vector<std::pair<int,ComPtr<ID3D12Resource>>> tombe;
 UINT fw=0,fh=0,lw=0,lh=0;DXGI_FORMAT copieFmt{};bool ok=false,bruit=false,mPing=false,tPing=false,pPing=false,reset=true;std::string erreur;
 Reglages reg;Options opt;Const c{};double temps=0,dernier=-1e9;V vo{},to{};V avantPrec{0,1,0};std::array<float,4> chaleur{},lisse{};uint32_t image=0;float phase=0;std::array<V,4> rouePrec{};bool precOk=false;
 struct Pt{V p;double t;};std::vector<Pt> piste;UINT iter=24;ID3D12Resource*scene=nullptr,*prof=nullptr,*sortie=nullptr;
 bool echec(const char*w,HRESULT h){char b[160];snprintf(b,160,"%s (0x%08X)",w,(unsigned)h);erreur=b;ok=false;return false;}
 bool tex(int i,DXGI_FORMAT f,UINT w,UINT h,UINT d){D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_DEFAULT};D3D12_RESOURCE_DESC r{};
  r.Dimension=d?D3D12_RESOURCE_DIMENSION_TEXTURE3D:D3D12_RESOURCE_DIMENSION_TEXTURE2D;r.Width=w;r.Height=h;r.DepthOrArraySize=UINT16(d?d:1);r.MipLevels=1;r.Format=f;r.SampleDesc.Count=1;r.Flags=D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
  if(t[i])tombe.push_back({32,t[i]});t[i].Reset();HRESULT hr=dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&r,D3D12_RESOURCE_STATE_UNORDERED_ACCESS,nullptr,IID_PPV_ARGS(&t[i]));
  if(FAILED(hr))return echec("texture",hr);st[i]=D3D12_RESOURCE_STATE_UNORDERED_ACCESS;fmt[i]=f;return true;}
 bool init(ID3D12Device*d){dev=d;
  D3D12_DESCRIPTOR_RANGE ra[2]{{D3D12_DESCRIPTOR_RANGE_TYPE_SRV,18,0,0,0},{D3D12_DESCRIPTOR_RANGE_TYPE_UAV,2,0,0,0}};D3D12_ROOT_PARAMETER rp[3]{};
  rp[0].ParameterType=D3D12_ROOT_PARAMETER_TYPE_CBV;for(int i=0;i<2;i++){rp[1+i].ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;rp[1+i].DescriptorTable={1,&ra[i]};}
  D3D12_STATIC_SAMPLER_DESC sa[2]{};for(int i=0;i<2;i++){sa[i].Filter=D3D12_FILTER_MIN_MAG_LINEAR_MIP_POINT;sa[i].AddressU=sa[i].AddressV=sa[i].AddressW=i?D3D12_TEXTURE_ADDRESS_MODE_WRAP:D3D12_TEXTURE_ADDRESS_MODE_CLAMP;sa[i].MaxLOD=D3D12_FLOAT32_MAX;sa[i].ShaderRegister=i;}
  D3D12_ROOT_SIGNATURE_DESC rd{3,rp,2,sa,D3D12_ROOT_SIGNATURE_FLAG_NONE};ComPtr<ID3DBlob> bl,er;
  auto ser=(PFN_D3D12_SERIALIZE_ROOT_SIGNATURE)GetProcAddress(LoadLibraryW(L"d3d12.dll"),"D3D12SerializeRootSignature");if(!ser)return echec("d3d12",0);
  HRESULT hr=ser(&rd,D3D_ROOT_SIGNATURE_VERSION_1,&bl,&er);if(FAILED(hr))return echec("signature",hr);
  if(FAILED(hr=dev->CreateRootSignature(0,bl->GetBufferPointer(),bl->GetBufferSize(),IID_PPV_ARGS(&rs))))return echec("signature",hr);
  struct{const void*p;size_t n;}co[NP]{
#define B(x) {g_##x,sizeof(g_##x)}
  B(Advect),B(Curl),B(Confine),B(Diverge),B(Clear1),B(Jacobi),B(Project),B(Predict),B(Transport),B(TrailStep),B(OccTrail),B(OccFine),B(Noise),B(Light),B(Ambient),B(MarchCS),B(Compose),B(ComposeOut)};
#undef B
  for(int i=0;i<NP;i++){D3D12_COMPUTE_PIPELINE_STATE_DESC pd{};pd.pRootSignature=rs.Get();pd.CS={co[i].p,co[i].n};if(FAILED(hr=dev->CreateComputePipelineState(&pd,IID_PPV_ARGS(&pso[i]))))return echec("shader",hr);}
  D3D12_DESCRIPTOR_HEAP_DESC hd{D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,RING*PAR,D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,0};
  if(FAILED(hr=dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&heap))))return echec("descriptors",hr);inc=dev->GetDescriptorHandleIncrementSize(hd.Type);
  D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_UPLOAD};D3D12_RESOURCE_DESC r{};r.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;r.Width=RING*2048;r.Height=r.DepthOrArraySize=r.MipLevels=1;r.SampleDesc.Count=1;r.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  static_assert(sizeof(Const)<=2048);if(FAILED(hr=dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&r,D3D12_RESOURCE_STATE_GENERIC_READ,nullptr,IID_PPV_ARGS(&cb))))return echec("buffer",hr);cb->Map(0,nullptr,(void**)&map);
  auto q=DXGI_FORMAT_R16G16B16A16_FLOAT,s=DXGI_FORMAT_R16_FLOAT;
  for(int i:{VEL,ADV,CURL,FORCED,MA,MB,PRED})if(!tex(i,q,128,128,64))return false;for(int i:{DIV,PA,PB})if(!tex(i,s,128,128,64))return false;
  for(int i:{TA,TB})if(!tex(i,q,320,320,20))return false;
  if(!tex(OCC,DXGI_FORMAT_R8_UNORM,40,40,3)||!tex(OCCF,DXGI_FORMAT_R8_UNORM,16,16,8)||!tex(LIGHT,s,64,64,32)||!tex(NOISE,q,64,64,64)||!tex(AMB,DXGI_FORMAT_R32G32B32A32_FLOAT,1,1,1))return false;
  bruit=false;reset=true;return ok=true;}
 static DXGI_FORMAT lisible(DXGI_FORMAT f){switch(f){case DXGI_FORMAT_R16G16B16A16_TYPELESS:return DXGI_FORMAT_R16G16B16A16_FLOAT;case DXGI_FORMAT_R32G32B32A32_TYPELESS:return DXGI_FORMAT_R32G32B32A32_FLOAT;
  case DXGI_FORMAT_R32_TYPELESS:case DXGI_FORMAT_D32_FLOAT:return DXGI_FORMAT_R32_FLOAT;case DXGI_FORMAT_R32G8X24_TYPELESS:case DXGI_FORMAT_D32_FLOAT_S8X24_UINT:return DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
  case DXGI_FORMAT_R24G8_TYPELESS:case DXGI_FORMAT_D24_UNORM_S8_UINT:return DXGI_FORMAT_R24_UNORM_X8_TYPELESS;case DXGI_FORMAT_R16_TYPELESS:case DXGI_FORMAT_D16_UNORM:return DXGI_FORMAT_R16_UNORM;
  case DXGI_FORMAT_R10G10B10A2_TYPELESS:return DXGI_FORMAT_R10G10B10A2_UNORM;case DXGI_FORMAT_R8G8B8A8_TYPELESS:return DXGI_FORMAT_R8G8B8A8_UNORM;default:return f;}}
 D3D12_CPU_DESCRIPTOR_HANDLE cpu(UINT i){auto h=heap->GetCPUDescriptorHandleForHeapStart();h.ptr+=SIZE_T(ring*PAR+i)*inc;return h;}
 D3D12_GPU_DESCRIPTOR_HANDLE gpu(UINT i){auto h=heap->GetGPUDescriptorHandleForHeapStart();h.ptr+=UINT64(ring*PAR+i)*inc;return h;}
 void srv(ID3D12Resource*r,DXGI_FORMAT f,bool d3){D3D12_SHADER_RESOURCE_VIEW_DESC d{};d.Format=f;d.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  if(d3){d.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE3D;d.Texture3D.MipLevels=1;}else{d.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;d.Texture2D.MipLevels=1;}dev->CreateShaderResourceView(r,&d,cpu(pos++));}
 int M(bool prec){return (mPing!=prec)?MB:MA;} int T(bool prec){return (tPing!=prec)?TB:TA;}
 void lectures(ID3D12GraphicsCommandList*l,int mat,int trail){UINT b=pos;
  int o[]={VEL,ADV,CURL,FORCED,DIV,pPing?PB:PA,mat,PRED,trail,OCC,OCCF,LIGHT,NOISE};for(int i:o)srv(t[i].Get(),fmt[i],true);
  srv(scene,scene?lisible(scene->GetDesc().Format):DXGI_FORMAT_R16G16B16A16_FLOAT,false);srv(prof,prof?lisible(prof->GetDesc().Format):DXGI_FORMAT_R32_FLOAT,false);
  srv(t[LOW].Get(),fmt[LOW],false);srv(t[LOWZ].Get(),fmt[LOWZ],false);srv(t[AMB].Get(),fmt[AMB],true);l->SetComputeRootDescriptorTable(1,gpu(b));}
 void passe(ID3D12GraphicsCommandList*l,Pass p,std::initializer_list<int> out,UINT x,UINT y,UINT z,ID3D12Resource*ext=nullptr){
  D3D12_RESOURCE_BARRIER ba[NB+1];UINT n=0;auto tr=[&](int i,D3D12_RESOURCE_STATES s){if(!t[i])return;if(st[i]==s){if(s==D3D12_RESOURCE_STATE_UNORDERED_ACCESS){ba[n]={};ba[n].Type=D3D12_RESOURCE_BARRIER_TYPE_UAV;ba[n++].UAV.pResource=t[i].Get();}return;}
   ba[n]={};ba[n].Transition={t[i].Get(),D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,st[i],s};st[i]=s;n++;};
  for(int i=0;i<NB;i++)tr(i,std::find(out.begin(),out.end(),i)!=out.end()?D3D12_RESOURCE_STATE_UNORDERED_ACCESS:D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
  if(ext){ba[n]={};ba[n].Type=D3D12_RESOURCE_BARRIER_TYPE_UAV;ba[n++].UAV.pResource=ext;}
  if(n)l->ResourceBarrier(n,ba);UINT b=pos;D3D12_UNORDERED_ACCESS_VIEW_DESC d{};
  auto uav=[&](ID3D12Resource*r,DXGI_FORMAT f,int prof3){d={};d.Format=f;if(prof3){d.ViewDimension=D3D12_UAV_DIMENSION_TEXTURE3D;d.Texture3D.WSize=UINT(-1);}else d.ViewDimension=D3D12_UAV_DIMENSION_TEXTURE2D;dev->CreateUnorderedAccessView(r,nullptr,&d,cpu(pos++));};
  if(ext)uav(ext,lisible(ext->GetDesc().Format),0);for(int i:out)uav(t[i].Get(),fmt[i],t[i]->GetDesc().Dimension==D3D12_RESOURCE_DIMENSION_TEXTURE3D);while(pos<b+2)uav(nullptr,DXGI_FORMAT_R16_FLOAT,0);
  l->SetComputeRootDescriptorTable(2,gpu(b));l->SetPipelineState(pso[p].Get());l->Dispatch(x,y,z);if(ext){D3D12_RESOURCE_BARRIER u{};u.Type=D3D12_RESOURCE_BARRIER_TYPE_UAV;u.UAV.pResource=ext;l->ResourceBarrier(1,&u);}}
 static float snap(float v,float p){return std::floor(v/p)*p;}
 // Return true when this frame needs smoke.
 bool prepare(const Scene&s,const Camera&cam,UINT W,UINT H_,DXGI_FORMAT f){
  for(size_t i=0;i<tombe.size();)if(--tombe[i].first<=0)tombe.erase(tombe.begin()+i);else i++;
  float dt=std::clamp(s.dt,0.f,.05f);temps+=dt;bool emet=false;std::array<float,4> em{};
  for(int k=2;k<4;k++){float g=s.valide?std::clamp(s.glisse[k],0.f,1.f):0;
   if(g>.02f)chaleur[k]=std::min(1.f,chaleur[k]+dt*(.45f+.55f*g)/std::clamp(opt.chauffe,.2f,5.f));else chaleur[k]=std::max(0.f,chaleur[k]-dt*.8f);
   float q=std::clamp((chaleur[k]-.05f)/.95f,0.f,1.f);q=q*q*(3-2*q);float vise=g>.02f?g*std::pow(q,opt.courbe):0;
   lisse[k]+=(vise-lisse[k])*(1-std::exp(-dt/std::max(.02f,vise>lisse[k]?opt.montee:opt.montee*.6f)));if(lisse[k]<.004f&&vise<=0)lisse[k]=0; // Smooth attack and decay.
   em[k]=lisse[k];emet|=em[k]>.01f||g>.1f;}
  if(emet){if(temps-dernier>opt.veille){reset=true;piste.clear();}dernier=temps;}
  if(temps-dernier>opt.veille){reset=true;return false;}
  // The caller restores the configured iteration budget each frame.
  if(opt.adaptive){
   double age=temps-dernier;
   if(age>4)iter=std::max(4u,(iter/2)&~1u);
   else if(age>1.5)iter=std::max(4u,((iter*3)/4)&~1u);
  }
  UINT nlw=std::max(64u,UINT(W*opt.resolution)),nlh=std::max(64u,UINT(H_*opt.resolution));
  if(!t[LOW]||nlw!=lw||nlh!=lh){lw=nlw;lh=nlh;if(!tex(LOW,DXGI_FORMAT_R16G16B16A16_FLOAT,lw,lh,0)||!tex(LOWZ,DXGI_FORMAT_R32_FLOAT,lw,lh,0))return false;}
  if(f!=DXGI_FORMAT_UNKNOWN&&(!t[COPIE]||fw!=W||fh!=H_||copieFmt!=f)){if(!tex(COPIE,f,W,H_,0))return false;copieFmt=f;}fw=W;fh=H_;
  const Voiture&m=s.moi;V no{snap(m.centre.x-8,.125f),snap(m.centre.y-8,.125f),snap(s.sol-.5f,.125f)};if((!s.valide||s.dt<=0)&&!reset)no=vo;
  V nt{snap(m.centre.x-80,.5f),snap(m.centre.y-80,.5f),snap(s.sol-1.5f,.5f)};if((!s.valide||s.dt<=0)&&!reset)nt=to;
  if(!reset&&len(no-vo)>12)reset=true; // Reset after a teleport.
  if(reset){piste.clear();precOk=false;}
  c.VolPrev=reset?no:vo;vo=c.VolO=no;c.TrailPrev=reset?nt:to;to=c.TrailO=nt;
  if(emet&&(piste.empty()||temps-piste.back().t>.2))piste.push_back({m.centre,temps});
  while(!piste.empty()&&temps-piste.front().t>opt.veille)piste.erase(piste.begin());
  V lo{m.centre.x-8,m.centre.y-8,to.z},hi{m.centre.x+8,m.centre.y+8,to.z+10};for(auto&p:piste){lo.x=std::min(lo.x,p.p.x-12);lo.y=std::min(lo.y,p.p.y-12);hi.x=std::max(hi.x,p.p.x+12);hi.y=std::max(hi.y,p.p.y+12);}
  c.BMin={std::max(lo.x,to.x+.5f),std::max(lo.y,to.y+.5f),lo.z};c.BMax={std::min(hi.x,to.x+159.5f),std::min(hi.y,to.y+159.5f),hi.z};
  culled=outsideView(c.BMin,c.BMax,cam,reg.RenderDistance);
  c.P[1]=F4(m.centre,s.sol);c.P[2]=F4(m.droite,m.demiLarg);c.P[3]=F4(m.avant,m.demiLong);c.P[4]=F4(m.vitesse,m.demiHaut);
  c.P[5]=F4(cam.pos);c.P[6]=F4(cam.droite,.5f*cam.px);c.P[7]=F4(cam.haut,.5f*cam.py);c.P[8]=F4(cam.avant);c.DepthA=cam.a;c.DepthB=cam.b;
  for(int k=0;k<4;k++){c.P[10+k]=F4(s.roue[k],em[k]);c.PrevWheel[k]=F4(rouePrec[k]);rouePrec[k]=s.roue[k];}
  c.WheelAct=F4(0,0,s.glisse[2],s.glisse[3]);c.PrevValid=precOk?1.f:0.f;precOk=s.valide;
  c.SimDelta=std::max(dt,.001f);c.SimYaw=reset||dt<=0?0:std::clamp(cross(avantPrec,m.avant).z/dt,-4.f,4.f);avantPrec=m.avant;
  c.Time=float(std::fmod(temps,4000.));c.AmbK=1-std::exp(-dt*3);c.Reset=reset?1.f:0.f;UINT n=0;
  // Vehicles already sorted nearest first on the game thread.
  for(const auto&a:s.autres){if(n>=6)break;if(a.centre.x<lo.x-6||a.centre.x>hi.x+6||a.centre.y<lo.y-6||a.centre.y>hi.y+6)continue;c.Traffic[n*4]=F4(a.centre,a.demiLarg);c.Traffic[n*4+1]=F4(a.droite,a.demiLong);c.Traffic[n*4+2]=F4(a.avant,a.demiHaut);c.Traffic[n*4+3]=F4(a.vitesse,1);n++;}
  c.TrafficCount=float(n);c.LowW=float(lw);c.LowH=float(lh);c.FullW=float(W);c.FullH=float(H_);c.Debug=opt.debug?1.f:0.f;float il=1/std::max(.01f,len(opt.lumiere));c.LightDir=opt.lumiere*il;
  c.SurfaceSoftness=opt.douceur;c.R=reg;c.Tint=opt.couleur;c.TintSuivi=opt.teinte;c.BurnJet=opt.jet;c.AmbGain=opt.gain;c.Young=opt.naissante;{float lx=0;for(int k=2;k<4;k++)lx=std::max(lx,std::abs(dot(s.roue[k]-m.centre,m.droite)));
   c.Caisse=F4(std::clamp(lx+.15f,m.demiLarg*.85f,m.demiLarg*1.16f),m.demiLong/.95f,std::clamp(opt.caisse,0.f,1.f),0);} // Tires sit near the outer edge of the body.
  {float vi=dot(m.vitesse,m.avant),se=vi<-.5f?-1.f:1.f;phase=std::fmod(phase+dt*(7.f+std::min(std::abs(vi)*.35f,6.f)),6.2831853f);c.Roule={se,opt.adaptive?1.f:0.f,opt.roulement,phase};}c.Image=float(image++%64);return true;}
 void debut(ID3D12GraphicsCommandList*l){ring=(ring+1)%RING;pos=0;memcpy(map+ring*2048,&c,sizeof c);ID3D12DescriptorHeap*h[]={heap.Get()};l->SetDescriptorHeaps(1,h);l->SetComputeRootSignature(rs.Get());l->SetComputeRootConstantBufferView(0,cb->GetGPUVirtualAddress()+ring*2048);}
 void simule(ID3D12GraphicsCommandList*l,bool avance){
  const UINT x=16,y=16,z=8;if(!bruit){lectures(l,M(false),T(false));passe(l,Noise,{NOISE},8,8,8);bruit=true;}
  if(!avance)return;int m0=M(false),m1=M(true),t0=T(false),t1=T(true);
  lectures(l,m0,t0);passe(l,Advect,{ADV},x,y,z);passe(l,Curl,{CURL},x,y,z);passe(l,Confine,{FORCED},x,y,z);passe(l,Diverge,{DIV},x,y,z);
  pPing=false;passe(l,Clear1,{PA},x,y,z);UINT ta=pos;lectures(l,m0,t0);pPing=true;UINT tb=pos;lectures(l,m0,t0);pPing=false;
  for(UINT i=0;i<(iter&~1u);i++){l->SetComputeRootDescriptorTable(1,gpu(i&1?tb:ta));passe(l,Jacobi,{i&1?PA:PB},x,y,z);}
  l->SetComputeRootDescriptorTable(1,gpu(ta));passe(l,Project,{VEL},x,y,z);passe(l,Predict,{PRED},x,y,z);passe(l,Transport,{m1},x,y,z);
  lectures(l,m1,t0);passe(l,TrailStep,{t1},40,40,5);lectures(l,m1,t1);passe(l,OccTrail,{OCC},10,10,1);passe(l,OccFine,{OCCF},4,4,2);passe(l,Light,{LIGHT},8,8,4);
  mPing=!mPing;tPing=!tPing;reset=false;}
 void eclaire(ID3D12GraphicsCommandList*l){lectures(l,M(false),T(false));passe(l,Ambient,{AMB},1,1,1);passe(l,MarchCS,{LOW,LOWZ},(lw+7)/8,(lh+7)/8,1);}
 // Before DLSS, composite into a copy to preserve the input image.
 ID3D12Resource* avant(ID3D12GraphicsCommandList*l,ID3D12Resource*coul,ID3D12Resource*pr,bool avance){scene=coul;prof=pr;debut(l);simule(l,avance);if(culled)return nullptr;eclaire(l);passe(l,Compose,{COPIE},(fw+7)/8,(fh+7)/8,1);
  D3D12_RESOURCE_BARRIER b{};b.Transition={t[COPIE].Get(),D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,st[COPIE],D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE};st[COPIE]=D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;l->ResourceBarrier(1,&b);return t[COPIE].Get();}
 // After DLSS, composite in place.
 void apres(ID3D12GraphicsCommandList*l,ID3D12Resource*coul,ID3D12Resource*pr,ID3D12Resource*out,bool avance){scene=coul;prof=pr;debut(l);simule(l,avance);if(culled)return;eclaire(l);auto d=out->GetDesc();passe(l,ComposeOut,{},UINT(d.Width+7)/8,(d.Height+7)/8,1,out);}
};
}
