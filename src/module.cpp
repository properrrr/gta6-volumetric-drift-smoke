// GTA VI volumetric drift smoke by robin00795. Proper NoRR fork.
// VISE ticks sample the vehicle, wheels, traffic and camera.
// The renderer composites simulated smoke during DLSS evaluation.
// The optional stock particle override points at an absent effect.
#include <vise.hpp>
#include <vise_game.hpp>
#include "renderer.hpp"
#include "minhook/include/MinHook.h"
#include <mutex>
#include <thread>
#include <atomic>
#include <fstream>
#include <filesystem>
#include <unordered_map>
#include <cstdarg>
using namespace fumee;
#ifndef FUMEE_ATTENTE
#define FUMEE_ATTENTE 160 // Quarter seconds before trying the fallback hook.
#endif
namespace {
HMODULE moi_dll;std::filesystem::path dossier;std::mutex jmx;
void journal(const char*f,...){char b[600];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);std::lock_guard g(jmx);static bool neuf=true;std::ofstream o(dossier/L"fumee_drift.log",neuf?std::ios::trunc:std::ios::app);neuf=false;SYSTEMTIME t;GetLocalTime(&t);char h[32];snprintf(h,32,"%02d:%02d:%02d ",t.wHour,t.wMinute,t.wSecond);o<<h<<b<<"\n";}
double secondes(){LARGE_INTEGER c,f;QueryPerformanceCounter(&c);QueryPerformanceFrequency(&f);return double(c.QuadPart)/double(f.QuadPart);}
// Settings
struct Conf{bool diagnostics=false;bool actif=true,vanilla=true,apres=false;Reglages r;Options o;UINT iter=24;};
Conf conf;std::mutex cmx;
void lire_conf(){static std::filesystem::file_time_type vu{};static bool prem=true;std::error_code e;auto p=dossier/L"fumee_drift.ini";auto t=std::filesystem::last_write_time(p,e);if(e||(!prem&&t==vu))return;vu=t;prem=false;
 std::unordered_map<std::string,float> v;std::ifstream f(p);std::string l;while(std::getline(f,l)){auto c=l.find_first_of(";#");if(c!=l.npos)l.resize(c);auto q=l.find('=');if(q==l.npos)continue;auto k=l.substr(0,q);k.erase(std::remove_if(k.begin(),k.end(),[](unsigned char x){return std::isspace(x);}),k.end());char*fin;auto s=l.substr(q+1);float x=std::strtof(s.c_str(),&fin);if(fin!=s.c_str()&&std::isfinite(x))v[k]=x;}
 for(auto pair: {std::pair{"Enabled","Actif"},{"HideStockSmoke","EnleverFumeeOrigine"},{"AfterDLSS","ApresDLSS"},{"WarmupSeconds","Chauffe"},{"BurnoutJet","Jet"},{"RiseSeconds","Montee"},{"TireRoll","Roulement"},{"BodyProtection","Carrosserie"},{"FreshSmoke","Naissante"},{"LightGain","Lumiere"},{"ColorTracking","SuiviCouleur"}}){
  auto it=v.find(pair.first);if(it!=v.end()){float val=it->second;v[pair.second]=val;}
 }
 Conf n;auto g=[&](const char*k,float&d,float lo,float hi){auto i=v.find(k);if(i!=v.end())d=std::clamp(i->second,lo,hi);};auto b=[&](const char*k,bool&d){auto i=v.find(k);if(i!=v.end())d=i->second>.5f;};
 b("Actif",n.actif);b("EnleverFumeeOrigine",n.vanilla);b("ApresDLSS",n.apres);b("Debug",n.o.debug);
 g("Resolution",n.o.resolution,.33f,1);g("Chauffe",n.o.chauffe,.2f,5);g("Jet",n.o.jet,0,15);g("Montee",n.o.montee,.02f,3);g("Roulement",n.o.roulement,0,3);g("Carrosserie",n.o.caisse,0,1);g("Naissante",n.o.naissante,0,.3f);g("Lumiere",n.o.gain,1,30);g("SuiviCouleur",n.o.teinte,0,1);
#define G(x,lo,hi) g(#x,n.r.x,lo,hi)
 G(EmissionRate,0,4);G(SourceWidth,.5f,1.8f);G(SourceLength,.5f,2);G(MaturationSeconds,.1f,1);G(MovingEmission,.1f,2);G(SourcePulse,0,.6f);G(WheelSwirl,0,3);G(WheelRadius,.2f,.9f);G(WheelSwirlWidth,.12f,.8f);G(WheelWake,0,3);G(Buoyancy,0,3);G(HeatLifetime,.5f,6);
 G(UpperStart,0,3);G(UpperTransition,.5f,4);G(UpperLift,0,2);G(LowerTurbulence,0,3);G(UpperTurbulence,0,4);G(TurbulenceScale,.4f,3);G(MotionSpeed,0,3);G(Vorticity,0,3);G(LowerHalfLife,.3f,20);G(UpperHalfLife,.3f,20);G(AirDrag,.3f,3);G(WindX,-5,5);G(WindY,-5,5);G(TrafficStrength,0,2);
 G(SmokeOpacity,.1f,4);G(SmokeBrightness,.1f,4);G(ShadowStrength,0,3);G(BillowContrast,.25f,3);G(UpperErosion,0,.4f);G(DetailScale,.4f,2);G(DetailStrength,0,1.5f);G(FarStepScale,.6f,2);G(RenderDistance,25,120);G(FineRaySteps,32,192);
#undef G
#include "quality.inl"
 std::lock_guard k(cmx);conf=n;journal("Proper NoRR preset %d, resolution %.3f, rays %.0f, distance %.0f m, solver %u, sleep %.1f s, adaptive %d",int(preset),n.o.resolution,n.r.FineRaySteps,n.r.RenderDistance,n.iter,n.o.veille,int(n.o.adaptive));}
// Game to render thread exchange
bool bon(V);
#include "native.hpp"
struct Paquet{Pose pose;float wx=0,wy=0;bool sampled=false,visible=false;Scene s;V cam;double t=0;uint64_t n=0;};
std::array<Paquet,16> hist;uint64_t nb=0;std::mutex hmx;
std::atomic<double> dessine{-1e9},vu_eval{-1e9};std::atomic<bool> pret{false},casse{false};
// Game thread
vise::Host hote(nullptr);vise_handle_t tick_h{};
std::unordered_map<std::string,uint64_t> noms;
uint64_t nom(const char*n){auto i=noms.find(n);if(i!=noms.end())return i->second;uint64_t h=0;const vise_host_api_v1*a=hote.get();if(a->resolve_native_name(a->ctx,{n,strlen(n)},&h)!=VISE_OK){h=0;journal("Missing game function %s",n);}noms[n]=h;return h;}
template<class R,class...A> std::optional<R> appel(const char*n,const A&...a){uint64_t h=nom(n);if(!h)return std::nullopt;vise::game::NativeInvoker i(hote);return i.try_call<R>(h,a...);}
template<class...A> void fais(const char*n,const A&...a){if(uint64_t h=nom(n)){vise::game::NativeInvoker i(hote);i.invoke_void(h,a...);}}
using Ent=vise::NativeHandle;V vv(vise::Vec3 a){return{a.x,a.y,a.z};}bool bon(V a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
bool meme(Ent a,Ent b){return !memcmp(&a,&b,sizeof a);}
uint32_t jo(const char*s){return vise::game::joaat32(s);}
struct Gabarit{V lo{-.95f,-2.3f,-.6f},hi{.95f,2.3f,.8f};bool roues=true;};
Gabarit gabarit(uint64_t modele){static std::unordered_map<uint64_t,Gabarit> m;auto i=m.find(modele);if(i!=m.end())return i->second;Gabarit g;vise::game::AlignedVec3 a,b;fais("MISC::GET_MODEL_DIMENSIONS",modele,&a,&b);
 V x=vv(a.to_vec3()),y=vv(b.to_vec3());if(bon(x)&&bon(y)&&y.x-x.x>.4f&&y.x-x.x<5&&y.y-x.y>1&&y.y-x.y<20){g.lo=x;g.hi=y;}
 if(appel<bool>("VEHICLE::IS_THIS_MODEL_A_BOAT",modele).value_or(false)||appel<bool>("VEHICLE::IS_THIS_MODEL_A_TRAIN",modele).value_or(false))g.roues=false;if(m.size()>400)m.clear();return m[modele]=g;}
bool mesure(Ent e,Voiture&v,Gabarit&g){auto p=appel<vise::Vec3>("ENTITY::GET_ENTITY_COORDS",e,true),f=appel<vise::Vec3>("ENTITY::GET_ENTITY_FORWARD_VECTOR",e),s=appel<vise::Vec3>("ENTITY::GET_ENTITY_SPEED_VECTOR",e,false);
 if(!p||!f||!s)return false;V a=vv(*p),b=vv(*f),c=vv(*s);if(!bon(a)||!bon(b)||!bon(c)||len(c)>150)return false;float l=std::sqrt(b.x*b.x+b.y*b.y);if(l<.25f)return false;
 v.avant={b.x/l,b.y/l,0};v.droite={v.avant.y,-v.avant.x,0};v.vitesse=c;g=gabarit(appel<uint64_t>("ENTITY::GET_ENTITY_MODEL",e).value_or(0));
 v.demiLarg=std::clamp((g.hi.x-g.lo.x)*.5f*.86f,.3f,1.6f);v.demiLong=std::clamp((g.hi.y-g.lo.y)*.5f*.95f,.6f,6.f);v.demiHaut=std::clamp((g.hi.z-g.lo.z)*.5f*.72f,.35f,1.5f);
 V m=(g.lo+g.hi)*.5f;v.centre=a+v.droite*m.x+v.avant*m.y+V{0,0,m.z};return true;}
Ent ma{};bool ai=false;std::array<int,4> os{};V avPrec;float lacet=0,air=0;std::vector<Ent> autour;double t_liste=0,t_van=-1e9,t_ini=0;bool van_pose=false;Scene derniere;bool a_derniere=false;double t_jeu=0;
const char*VAN[]={"wheel_burnout_hard","wheel_burnout_hard_bike","wheel_burnout_hard_open","wheel_burnout_hard_open_lrg","wheel_fric_generic_hard","wheel_fric_generic_hard_dusty"};
void vanilla(bool enlever){for(auto n:VAN){int32_t h=(int32_t)jo(n);fais("GRAPHICS::RESET_PARTICLE_FX_OVERRIDE",h);if(enlever)fais("GRAPHICS::SET_PARTICLE_FX_OVERRIDE",h,(int32_t)jo("fumee_drift_aucun_effet"));}
 if(enlever!=van_pose)journal(enlever?"Stock tire smoke disabled":"Stock tire smoke restored");van_pose=enlever;}
void lister(V p){autour.clear();auto set=appel<int32_t>("ITEMSETS::CREATE_ITEMSET",true);if(!set)return;appel<int32_t>("ENTITY::_GET_ENTITIES_NEAR_POINT",vise::Vec3{p.x,p.y,p.z},55.f,*set,2);
 int n=std::min(appel<int32_t>("ITEMSETS::GET_ITEMSET_SIZE",*set).value_or(0),40);for(int i=0;i<n;i++){auto it=appel<int32_t>("ITEMSETS::GET_INDEXED_ITEM_IN_ITEMSET",i,*set);if(!it)continue;auto e=appel<Ent>("MISC::_GET_VEHICLE_FROM_INDEXED_ITEM",*it);if(e&&e->valid()&&!(ai&&meme(*e,ma)))autour.push_back(*e);}
 fais("ITEMSETS::DESTROY_ITEMSET",*set);}
void image_jeu(float dt){
 double t=secondes();t_jeu+=dt;if(t>t_ini){t_ini=t+1;lire_conf();}Conf c;{std::lock_guard g(cmx);c=conf;}
 bool marche=c.actif&&pret&&!casse&&t-dessine.load()<1; // Hide stock particles only while custom smoke is active.
 if((marche&&c.vanilla)!=van_pose||(van_pose&&t-t_van>4)){vanilla(marche&&c.vanilla);t_van=t;}
 if(!c.actif)return;
 auto ped=appel<Ent>("PLAYER::PLAYER_PED_ID");Scene s;s.dt=dt;bool ok=false;
 if(ped&&ped->valid()){bool dedans=appel<bool>("PED::IS_PED_IN_ANY_VEHICLE",*ped,false,false,false).value_or(false);
  if(dedans){auto v=appel<Ent>("PED::GET_VEHICLE_PED_IS_USING",*ped,false);if(v&&v->valid()&&!(ai&&meme(*v,ma))){ma=*v;ai=true;avPrec={};lacet=0;const char*o[]={"wheel_lf","wheel_rf","wheel_lr","wheel_rr"};for(int i=0;i<4;i++)os[i]=appel<int32_t>("ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME",ma,jo(o[i])).value_or(-1);journal("Vehicle wheel indices %d %d %d %d",os[0],os[1],os[2],os[3]);}}
  Gabarit g;if(ai&&!appel<bool>("ENTITY::DOES_ENTITY_EXIST",ma).value_or(false))ai=false;
  if(ai&&mesure(ma,s.moi,g)&&g.roues){ok=true;Voiture&m=s.moi;V base=m.centre-V{0,0,(g.hi.z+g.lo.z)*.5f};float bas=base.z+g.lo.z;
   static const float gx[]={-1,1,-1,1},gy[]={1,1,-1,-1};bool reel=false;
   for(int i=0;i<4;i++){int b=os[i];if(b<0&&i%2)b=os[i-1];std::optional<vise::Vec3> w;if(b>=0)w=appel<vise::Vec3>("ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE",ma,b);V q{};
    if(w)q=vv(*w);if(w&&bon(q)&&len(q-m.centre)<12){s.roue[i]=q;reel|=i>1;}else{s.roue[i]=base+m.droite*(gx[i]*(m.demiLarg-.08f))+m.avant*((gy[i]>0?g.hi.y:g.lo.y)*.62f);s.roue[i].z=bas+.33f;}}
   s.sol=reel?std::min(s.roue[2].z,s.roue[3].z)-.33f:bas;static float ray=.33f;for(int i=0;i<4;i++)s.roue[i].z=std::max(s.roue[i].z-ray,s.sol-.1f)+.22f;
   if(dt>0&&len(avPrec)>.5f)lacet+=(std::clamp(cross(avPrec,m.avant).z/dt,-5.f,5.f)-lacet)*std::min(1.f,dt*15);avPrec=m.avant;
   float vit=len(m.vitesse);bool burn=appel<bool>("VEHICLE::IS_VEHICLE_IN_BURNOUT",ma).value_or(false);bool sol=appel<bool>("VEHICLE::IS_VEHICLE_ON_ALL_WHEELS",ma).value_or(true);air=sol?0:air+dt;
   for(int i=2;i<4;i++){V loc=m.vitesse+cross(V{0,0,lacet},s.roue[i]-m.centre);float cote=std::abs(dot(loc,m.droite)),av=std::abs(dot(loc,m.avant));
    float d=vit<3?0:std::clamp((cote-1.3f)/std::max(1.8f,av*.24f),0.f,1.f);if(burn)d=std::max(d,vit<4?1.f:.7f);if(!dedans||air>.3f)d=0;s.glisse[i]=d;}
   if(t>t_liste){t_liste=t+.4;lister(m.centre);}for(auto&e:autour){if(s.autres.size()>=20)break;Voiture o;Gabarit h;if(mesure(e,o,h))s.autres.push_back(o);}
   std::sort(s.autres.begin(),s.autres.end(),[&](const Voiture&a,const Voiture&b){return len(a.centre-s.moi.centre)<len(b.centre-s.moi.centre);});if(s.autres.size()>10)s.autres.resize(10);}}
 if(ok){s.valide=true;derniere=s;a_derniere=true;}else if(a_derniere){s=derniere;s.dt=dt;s.glisse={};s.moi.vitesse={};s.autres.clear();}else return;
 Paquet p;p.s=s;p.t=t;auto cam=appel<vise::Vec3>("CAMERA::GET_FINAL_RENDERED_CAM_COORD");auto rot=appel<vise::Vec3>("CAMERA::GET_FINAL_RENDERED_CAM_ROT",2);
 auto fov=appel<float>("CAMERA::GET_FINAL_RENDERED_CAM_FOV");
 if(!cam||!rot||!fov||!(*fov>1&&*fov<179)){
  cam=appel<vise::Vec3>("CAMERA::GET_GAMEPLAY_CAM_COORD");
  rot=appel<vise::Vec3>("CAMERA::GET_GAMEPLAY_CAM_ROT",2);
  fov=appel<float>("CAMERA::GET_GAMEPLAY_CAM_FOV");
 }
 p.cam=cam?vv(*cam):V{};
 if(cam&&rot&&fov){
  p.pose={vv(*rot),*fov,appel<float>("CAMERA::GET_FINAL_RENDERED_CAM_NEAR_CLIP").value_or(.1f),
   appel<float>("CAMERA::GET_FINAL_RENDERED_CAM_FAR_CLIP").value_or(5000.f),true};
 }
 static double lastSample=-100;
 if(c.diagnostics && s.valide && t-lastSample>2.0){
  lastSample=t;
  V wheel=s.roue[2];
  p.sampled=true;
  p.visible=appel<bool>("GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD",vise::Vec3{wheel.x,wheel.y,wheel.z},&p.wx,&p.wy).value_or(false);
 }
 std::lock_guard g(hmx);p.n=++nb;hist[nb%16]=std::move(p);
}
void VISE_CALL tick(void*,double dt){if(!hote.has_natives()||!(dt>0))return;static double ref=0;try{image_jeu(float(std::min(dt,.1)));}catch(...){if(!ref)journal("Game tick failed");ref=1;}}
// Render thread
using Eval=unsigned(*)(ID3D12GraphicsCommandList*,const void*,void*,void*);Eval vrai=nullptr;
struct Carte{void*p;template<class F>F f(int i){return ((F*)*(void***)p)[i];} // NVIDIA function order verified in LMB.
 void*res(const char*n){void*r=nullptr;return f<unsigned(*)(void*,const char*,void**)>(9)(p,n,&r)==1?r:nullptr;}void*ptr(const char*n){void*r=nullptr;return f<unsigned(*)(void*,const char*,void**)>(8)(p,n,&r)==1?r:nullptr;}
 unsigned u(const char*n){unsigned r=0;return f<unsigned(*)(void*,const char*,unsigned*)>(12)(p,n,&r)==1?r:0;}void met(const char*n,void*r){f<void(*)(void*,const char*,void*)>(1)(p,n,r);}};
Moteur moteur;std::mutex rmx;std::atomic<int> etat{0};thread_local int prof=0;double t_img=0;float mv[4][4],mc[4][4];double t_mat=-1e9;uint64_t vu_n=0;double t_n=0;uint64_t faits=0;double cpu=0;
void dis(const char*c,const char*f,...){static std::mutex m;static std::unordered_map<std::string,int> d;std::lock_guard g(m);if(d[c]++)return;char b[400];va_list a;va_start(a,f);vsnprintf(b,400,f,a);va_end(a);journal("%s",b);}
bool camera(Carte k,Camera&c){double t=secondes();auto*a=(float*)k.ptr("WorldToViewMatrix"),*b=(float*)k.ptr("ViewToClipMatrix");if(a&&b){memcpy(mv,a,64);memcpy(mc,b,64);t_mat=t;}else return false;
 float w=mc[2][3];if(std::abs(std::abs(w)-1)>.01f||mc[0][0]<=0||mc[1][1]<=0)return false;V r{mv[0][0],mv[1][0],mv[2][0]},u{mv[0][1],mv[1][1],mv[2][1]},f{mv[0][2],mv[1][2],mv[2][2]};if(std::abs(len(r)-1)>.02f||std::abs(len(f)-1)>.02f)return false;
 c.pos=(r*mv[3][0]+u*mv[3][1]+f*mv[3][2])*-1.f;c.droite=r;c.haut=u;c.avant=f*w;c.px=mc[0][0];c.py=mc[1][1];c.a=mc[3][2];c.b=mc[2][2]/w;return bon(c.pos)&&c.a!=0;}
// The game prepares the next frame concurrently. Match the camera to a recent sample.
bool choisir(const Camera&c,Scene&s,bool&pause){std::lock_guard g(hmx);if(!nb)return false;double t=secondes();if(vu_n!=nb){vu_n=nb;t_n=t;}pause=t-t_n>.2;const Paquet*m=nullptr;float md=1e9f;
 for(uint64_t i=0;i<8&&i<nb;i++){auto&p=hist[(nb-i)%16];float d=len(p.cam-c.pos);if(d<md-.002f){md=d;m=&p;}}if(!m)return false;
 dis("cal","Camera offset %.2f m, sample age %llu frames",md,(unsigned long long)(nb-m->n));if(md>40)return false;s=m->s;
 float v=len(s.moi.vitesse);if(!pause&&v>2){V d=s.moi.vitesse*(1/v);float k=std::clamp(dot(c.pos-m->cam,d),-v*.06f,v*.06f);V o=d*k;s.moi.centre=s.moi.centre+o;for(auto&r:s.roue)r=r+o;}return true;}
bool dessiner(ID3D12GraphicsCommandList*l,Carte k,bool avant,ID3D12Resource*&remplace,bool&ap){
 auto*co=(ID3D12Resource*)k.res("Color"),*de=(ID3D12Resource*)k.res("Depth");if(!co||!de)return false;if(avant){vu_eval=secondes();dis("ap","First DLSS evaluation received");}
 Conf c;{std::lock_guard g(cmx);c=conf;}if(!c.actif||casse)return false;ap=c.apres;if(avant==c.apres)return false;
 int e=etat.load();if(e==0){ComPtr<ID3D12Device> d;if(FAILED(l->GetDevice(IID_PPV_ARGS(&d))))return false;etat=1;std::thread([d]{bool r=false;try{r=moteur.init(d.Get());}catch(...){}if(r){journal("Smoke engine ready");etat=2;pret=true;}else{journal("Smoke initialization failed %s",moteur.erreur.c_str());casse=true;}}).detach();return false;}if(e!=2)return false;
 double t0=secondes();std::lock_guard g(rmx);Camera cam;Scene s;bool pause=false;
 UINT W=k.u("DLSS.Render.Subrect.Dimensions.Width"),H=k.u("DLSS.Render.Subrect.Dimensions.Height");auto dc=co->GetDesc(),dd=de->GetDesc();if(!W||!H){W=UINT(dc.Width);H=dc.Height;}if(W>dc.Width||H>dc.Height||W>dd.Width||H>dd.Height||dc.SampleDesc.Count>1||dd.SampleDesc.Count>1||W<64||H<64){dis("taille","Unsupported input dimensions, skipping smoke");return false;}
 if(camera(k,cam)&&bon(cam.avant)&&std::isfinite(cam.a)&&std::isfinite(cam.b)&&cam.px>0&&cam.py>0&&choisir(cam,s,pause)){
  dis("matrix","DLSS matrices available");
 }else{
  std::lock_guard lock(hmx);
  if(!nb)return false;
  const auto& pkt=hist[nb%16];
  if(t0-pkt.t>.25||!projectPose(pkt.pose,pkt.cam,float(W)/H,cam)){
   dis("badpose","NoRR: invalid or stale VISE camera, skipping");return false;
  }
  s=pkt.s;
  static uint64_t logged=0;
  if(pkt.sampled&&pkt.n!=logged){
   logged=pkt.n;
   float u=0,v=0;
   bool ok=wheelUV(cam,s.roue[2],u,v);
   journal("NoRR rotRad %.3f %.3f %.3f FOV %.2f wheel game %d %.4f %.4f smoke %d %.4f %.4f",
    pkt.pose.rot.x,pkt.pose.rot.y,pkt.pose.rot.z,pkt.pose.fov,int(pkt.visible),pkt.wx,pkt.wy,int(ok),u,v);
  }
  dis("native","NoRR: VISE camera active, FOV %.2f, aspect %.4f, depth %.5f / %.7f",pkt.pose.fov,float(W)/H,cam.a,cam.b);
 }
 float dt=float(std::clamp(t0-t_img,0.,.05));t_img=t0;if(pause)dt=0;s.dt=dt;moteur.reg=c.r;moteur.opt=c.o;moteur.iter=c.iter;
 if(!moteur.prepare(s,cam,W,H,c.apres?DXGI_FORMAT_UNKNOWN:DXGI_FORMAT_R16G16B16A16_FLOAT))return false;
 dis("fmt","First smoke frame %ux%u, color format %d, depth format %d, %s DLSS",W,H,(int)dc.Format,(int)dd.Format,c.apres?"after":"before");
 if(c.apres){auto*o=(ID3D12Resource*)k.res("Output");if(!o||!(o->GetDesc().Flags&D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS))return false;moteur.apres(l,co,de,o,dt>0);}else remplace=moteur.avant(l,co,de,dt>0);
 if(moteur.culled||(!c.apres&&!remplace))return false;dis("draw","Proper NoRR: smoke commands recorded");dessine=t0;faits++;cpu+=secondes()-t0;if(faits%600==0)journal("%llu smoke frames, CPU recording avg %.3f ms, smoke buffer %ux%u, solver %u",(unsigned long long)faits,cpu/faits*1000,moteur.lw,moteur.lh,moteur.iter);return true;}
bool garde(ID3D12GraphicsCommandList*l,void*p,bool av,ID3D12Resource**r,bool*ap){__try{return dessiner(l,Carte{p},av,*r,*ap);}__except(EXCEPTION_EXECUTE_HANDLER){casse=true;return false;}}
unsigned detour(ID3D12GraphicsCommandList*l,const void*h,void*p,void*cb){if(prof||!l||!p||casse)return vrai(l,h,p,cb);struct G{G(){prof++;}~G(){prof--;}}g;
 ID3D12Resource*r=nullptr;bool ap=false;bool d=garde(l,p,true,&r,&ap);Carte k{p};void*anc=nullptr;if(d&&r){anc=k.res("Color");k.met("Color",r);}unsigned res=vrai(l,h,p,cb);if(anc)k.met("Color",anc);
 if(!d&&ap&&res==1){bool x;garde(l,p,false,&r,&x);}if(casse)dis("casse","Smoke disabled after a rendering error");return res;}
std::atomic<bool> fin{false};void**case_eval=nullptr;
// LMB stores six consecutive NGX functions. Replace only the Evaluate slot.
// Leave the driver entry point intact for DLSS 5 NR and MFG Unlocker.
// Resolve functions as the host sees them, including overrides from other mods.
using Proc=FARPROC(WINAPI*)(HMODULE,LPCSTR);Proc proc_lmb(){auto*b=(uint8_t*)GetModuleHandleW(nullptr);auto*nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);auto&d=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];if(!d.VirtualAddress)return nullptr;
 for(auto*i=(IMAGE_IMPORT_DESCRIPTOR*)(b+d.VirtualAddress);i->Name;i++){if(!i->OriginalFirstThunk)continue;auto*n=(IMAGE_THUNK_DATA*)(b+i->OriginalFirstThunk),*t=(IMAGE_THUNK_DATA*)(b+i->FirstThunk);for(;n->u1.AddressOfData;n++,t++)if(!IMAGE_SNAP_BY_ORDINAL(n->u1.Ordinal)&&!strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(b+n->u1.AddressOfData))->Name,"GetProcAddress"))return (Proc)t->u1.Function;}return nullptr;}
void**table_lmb(HMODULE ngx){static const char*nm[]={"NVSDK_NGX_D3D12_GetCapabilityParameters","NVSDK_NGX_D3D12_AllocateParameters","NVSDK_NGX_D3D12_DestroyParameters","NVSDK_NGX_D3D12_CreateFeature","NVSDK_NGX_D3D12_EvaluateFeature","NVSDK_NGX_D3D12_ReleaseFeature"};
 auto lmb=proc_lmb();void*f[6],*g[6];for(int i=0;i<6;i++){f[i]=(void*)GetProcAddress(ngx,nm[i]);g[i]=lmb?(void*)lmb(ngx,nm[i]):f[i];}auto*b=(uint8_t*)GetModuleHandleW(nullptr);auto*nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);auto*s=IMAGE_FIRST_SECTION(nt);
 for(int k=0;k<nt->FileHeader.NumberOfSections;k++){if(!(s[k].Characteristics&IMAGE_SCN_MEM_WRITE))continue;auto*a=(void**)(b+s[k].VirtualAddress);size_t n=s[k].Misc.VirtualSize/8;for(size_t i=0;i+6<=n;i++){int c=0;for(int q=0;q<6;q++)c+=a[i+q]&&(a[i+q]==f[q]||a[i+q]==g[q]);if(c<3||!a[i+4])continue;
  MEMORY_BASIC_INFORMATION m;if(!VirtualQuery(a[i+4],&m,sizeof m)||!(m.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)))continue;journal("Found LMB DLSS table (%d of 6 functions matched)",c);return a+i+4;}}return nullptr;}
bool par_detour(void*f){auto i0=MH_Initialize();if(i0!=MH_OK&&i0!=MH_ERROR_ALREADY_INITIALIZED)return false;auto a=MH_CreateHook(f,(void*)&detour,(void**)&vrai);auto b=a==MH_OK?MH_EnableHook(f):a;if(b==MH_OK){journal("DLSS fallback hook active");return true;}
 auto*c=(uint8_t*)f;journal("Hook failed (%d), function prefix : %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x %02x",(int)b,c[0],c[1],c[2],c[3],c[4],c[5],c[6],c[7],c[8],c[9],c[10],c[11],c[12],c[13],c[14],c[15]);vrai=nullptr;return false;}
void attendre(){for(int i=0,vu=0;i<3600&&!fin;i++){Sleep(250);HMODULE m=GetModuleHandleW(L"_nvngx.dll");if(!m)m=GetModuleHandleW(L"nvngx.dll");if(!m)continue;
  if(void**c=table_lmb(m)){vrai=(Eval)*c;case_eval=c;if(InterlockedCompareExchangePointer(c,(void*)&detour,(void*)vrai)==(void*)vrai){journal("LMB DLSS hook active");return;}case_eval=nullptr;}
  if(++vu==FUMEE_ATTENTE){journal("LMB table unavailable, trying fallback hook");if(void*f=(void*)GetProcAddress(m,"NVSDK_NGX_D3D12_EvaluateFeature"))if(par_detour(f))return;}}
 if(!fin)journal("DLSS unavailable, smoke disabled");}
}
BOOL WINAPI DllMain(HMODULE h,DWORD r,LPVOID){if(r==DLL_PROCESS_ATTACH){moi_dll=h;DisableThreadLibraryCalls(h);}return TRUE;}
VISE_PLUGIN_ENTRY(const vise_host_api_v1*host,vise_plugin_info_v1*info){
 vise::Host a(host);if(auto s=a.check();s!=VISE_OK)return s;if(hote)return VISE_ERR_ALREADY_REGISTERED;if(auto s=vise::fill_info(info,"fumee-drift","2.3.0-proper.1","fumee-drift");s!=VISE_OK)return s;
 wchar_t b[1024];GetModuleFileNameW(moi_dll,b,1024);dossier=std::filesystem::path(b).parent_path();hote=a;if(auto s=a.register_tick(tick,nullptr,&tick_h);s!=VISE_OK){hote=vise::Host(nullptr);return s;}
 journal("Volumetric Drift Smoke 2.3.0-proper.1 loaded");lire_conf();std::thread(attendre).detach();return VISE_OK;}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*host){if(hote.get()!=host)return;fin=true;casse=true;if(case_eval)InterlockedCompareExchangePointer(case_eval,(void*)vrai,(void*)&detour);else if(vrai)MH_DisableHook(MH_ALL_HOOKS);(void)hote.unregister_tick(tick_h);hote=vise::Host(nullptr);}
