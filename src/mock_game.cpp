// Integration test with the actual ASI and simulated VISE and DLSS hosts.
#include "renderer.hpp"
#include <vise.hpp>
#include <vise_game.hpp>
#include <dxgi1_6.h>
#include <d3d12sdklayers.h>
#include <map>
#include <set>
#include <cstdio>
using namespace fumee;
std::map<std::string,uint64_t> ids;std::map<uint64_t,std::string> rev;std::map<std::string,int> compte;std::map<int,int> remplace;vise_tick_fn tickfn;std::set<std::string> absents;
V pos,av,vit,campos;bool burn=false,dedans=true,oscherche=true;int refusos=0;
uint64_t v2(float a,float b){uint32_t x,y;memcpy(&x,&a,4);memcpy(&y,&b,4);return x|(uint64_t(y)<<32);}
void rv(vise_native_ctx_v1*c,V v){c->returns[0]=v2(v.x,v.y);c->returns[1]=v2(v.z,0);c->return_count=2;}void ri(vise_native_ctx_v1*c,uint64_t v){c->returns[0]=v;c->return_count=1;}
vise_status_t VISE_CALL inv(void*,uint64_t h,vise_native_ctx_v1*c){auto&n=rev[h];compte[n]++;auto has=[&](const char*s){return n.find(s)!=n.npos;};bool moi=c->args[0]==7;V p=moi?pos:pos+V{4,-9,0};V dr{av.y,-av.x,0};
 if(has("PLAYER_PED_ID")){c->returns[0]=5;c->returns[1]=1;c->return_count=2;}else if(has("IS_PED_IN_ANY"))ri(c,dedans);else if(has("GET_VEHICLE_PED_IS_USING")){c->returns[0]=7;c->returns[1]=1;c->return_count=2;}
 else if(has("DOES_ENTITY_EXIST")||has("ON_ALL_WHEELS"))ri(c,1);else if(has("IN_BURNOUT"))ri(c,burn);else if(has("GET_ENTITY_COORDS"))rv(c,p);else if(has("FORWARD_VECTOR"))rv(c,av);else if(has("SPEED_VECTOR"))rv(c,moi?vit:V{0,5,0});
 else if(has("GET_ENTITY_MODEL"))ri(c,0x1234567890abcdefull);else if(has("GET_MODEL_DIMENSIONS")){float a[4]={-.95f,-2.3f,-.55f,0},b[4]={.95f,2.3f,.8f,0};memcpy((void*)c->args[1],a,16);memcpy((void*)c->args[2],b,16);c->return_count=0;}
 else if(has("BONE_INDEX")){uint32_t q=(uint32_t)c->args[2];int r=-1;const char*o[]={"wheel_lf","wheel_rf","wheel_lr","wheel_rr"};for(int i=0;i<4;i++)if(q==vise::game::joaat32(o[i]))r=i+10;if(r<0)refusos++;ri(c,uint64_t(int64_t(r)));}
 else if(has("WORLD_POSITION_OF_ENTITY_BONE")){int i=int(c->args[2])-10;rv(c,pos+dr*(i%2?.8f:-.8f)+av*(i<2?1.35f:-1.35f)+V{0,0,-.22f});}
 else if(has("CREATE_ITEMSET"))ri(c,3);else if(has("GET_ITEMSET_SIZE"))ri(c,2);else if(has("GET_INDEXED_ITEM"))ri(c,c->args[0]+1);else if(has("_GET_VEHICLE_FROM")){c->returns[0]=6+c->args[0];c->returns[1]=1;c->return_count=2;}
 else if(has("FINAL_RENDERED_CAM_COORD"))rv(c,campos);
 else if(has("FINAL_RENDERED_CAM_ROT"))rv(c,{0,0,std::atan2(-av.x,av.y)});
 else if(has("FINAL_RENDERED_CAM_FOV"))ri(c,v2(48.f,0));
 else if(has("FINAL_RENDERED_CAM_NEAR_CLIP"))ri(c,v2(.1f,0));
 else if(has("FINAL_RENDERED_CAM_FAR_CLIP"))ri(c,v2(5000.f,0));else if(has("SET_PARTICLE_FX_OVERRIDE"))remplace[(int)c->args[0]]=(int)c->args[1];else if(has("RESET_PARTICLE_FX_OVERRIDE"))remplace.erase((int)c->args[0]);else ri(c,0);return VISE_OK;}
vise_status_t VISE_CALL resol(void*,vise_str_view_t n,uint64_t*o){static std::string prof;static bool lu=false;if(!lu){lu=true;const char*np_=getenv("VISE_NATIVES");FILE*f=fopen(np_?np_:"natives.json","rb");char b[65536];size_t k;while(f&&(k=fread(b,1,65536,f))>0)prof.append(b,k);if(f)fclose(f);}
 std::string s(n.data,n.len);if(prof.find("\""+s+"\"")==prof.npos){absents.insert(s);return VISE_ERR_NOT_FOUND;}auto&i=ids[s];if(!i){i=ids.size()+1000;rev[i]=s;}*o=i;return VISE_OK;}
void VISE_CALL lg(void*,vise_log_level_t,vise_str_view_t){}vise_status_t VISE_CALL rt(void*,vise_tick_fn f,void*,vise_handle_t*h){tickfn=f;*h={1,1};return VISE_OK;}vise_status_t VISE_CALL ut(void*,vise_handle_t){return VISE_OK;}
vise_status_t VISE_CALL cap(void*,vise_str_view_t,int32_t*o){*o=1;return VISE_OK;}vise_status_t VISE_CALL ru(void*,vise_str_view_t,vise_ui_fn,void*,vise_handle_t*){return VISE_OK;}vise_status_t VISE_CALL ii(void*,uint32_t,uint32_t,vise_native_ctx_v1*){return VISE_OK;}
struct Params{void**vt;std::map<std::string,void*> r;std::map<std::string,unsigned> u;};
void sr(Params*p,const char*n,void*v){p->r[n]=v;}unsigned gr(Params*p,const char*n,void**o){auto i=p->r.find(n);if(i==p->r.end())return 0xBAD00000;*o=i->second;return 1;}unsigned gu(Params*p,const char*n,unsigned*o){auto i=p->u.find(n);if(i==p->u.end())return 0xBAD00000;*o=i->second;return 1;}
#define DIRE(c,m) do{bool k_=(c);printf("%s %s\n",k_?"OK   ":"FAIL",m);if(!k_)rate++;}while(0)
uint8_t octet0=0;void*volatile table[8]; // Match the LMB table layout.
int main(int ac,char**av_){bool detour=ac>1;int rate=0;ComPtr<ID3D12Debug> dbg;D3D12GetDebugInterface(IID_PPV_ARGS(&dbg));if(dbg)dbg->EnableDebugLayer();ComPtr<IDXGIFactory6> fa;CreateDXGIFactory1(IID_PPV_ARGS(&fa));ComPtr<IDXGIAdapter1> ad;fa->EnumAdapterByGpuPreference(0,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,IID_PPV_ARGS(&ad));ComPtr<ID3D12Device> dev;D3D12CreateDevice(ad.Get(),D3D_FEATURE_LEVEL_12_0,IID_PPV_ARGS(&dev));
 ComPtr<ID3D12CommandQueue> q;D3D12_COMMAND_QUEUE_DESC qd{};dev->CreateCommandQueue(&qd,IID_PPV_ARGS(&q));ComPtr<ID3D12CommandAllocator> al;dev->CreateCommandAllocator(qd.Type,IID_PPV_ARGS(&al));ComPtr<ID3D12GraphicsCommandList> l;dev->CreateCommandList(0,qd.Type,al.Get(),nullptr,IID_PPV_ARGS(&l));ComPtr<ID3D12Fence> fe;dev->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fe));UINT64 fv=0;
 const int W=1280,H=544;auto mk=[&](DXGI_FORMAT f,D3D12_RESOURCE_STATES s,D3D12_RESOURCE_FLAGS fl){ComPtr<ID3D12Resource> r;D3D12_HEAP_PROPERTIES hp{D3D12_HEAP_TYPE_DEFAULT};D3D12_RESOURCE_DESC d{};d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=W;d.Height=H;d.DepthOrArraySize=d.MipLevels=1;d.Format=f;d.SampleDesc.Count=1;d.Flags=fl;dev->CreateCommittedResource(&hp,D3D12_HEAP_FLAG_NONE,&d,s,nullptr,IID_PPV_ARGS(&r));return r;};
 auto R=D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;auto RT=D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;auto col=mk(DXGI_FORMAT_R11G11B10_FLOAT,D3D12_RESOURCE_STATE_RENDER_TARGET,RT);auto dep=mk(DXGI_FORMAT_R32_FLOAT,D3D12_RESOURCE_STATE_RENDER_TARGET,RT);auto out=mk(DXGI_FORMAT_R16G16B16A16_FLOAT,D3D12_RESOURCE_STATE_UNORDERED_ACCESS,D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
 ComPtr<ID3D12DescriptorHeap> rh;D3D12_DESCRIPTOR_HEAP_DESC hd{D3D12_DESCRIPTOR_HEAP_TYPE_RTV,2};dev->CreateDescriptorHeap(&hd,IID_PPV_ARGS(&rh));auto h0=rh->GetCPUDescriptorHandleForHeapStart();auto h1=h0;h1.ptr+=dev->GetDescriptorHandleIncrementSize(hd.Type);dev->CreateRenderTargetView(col.Get(),nullptr,h0);dev->CreateRenderTargetView(dep.Get(),nullptr,h1);float g[4]={.15f,.15f,.15f,1},z[4]={.001f,0,0,0};l->ClearRenderTargetView(h0,g,0,nullptr);l->ClearRenderTargetView(h1,z,0,nullptr);
 for(auto r:{col.Get(),dep.Get()}){D3D12_RESOURCE_BARRIER b{};b.Transition={r,0xffffffff,D3D12_RESOURCE_STATE_RENDER_TARGET,R};l->ResourceBarrier(1,&b);}
 HMODULE ng=LoadLibraryW(L"_nvngx.dll");if(!ng){printf("FAIL mock DLSS\n");return 1;}wchar_t np[512];GetModuleFileNameW(ng,np,512);printf("mock DLSS : %ls\n",np);auto ev=(unsigned(*)(void*,const void*,void*,void*))GetProcAddress(ng,"NVSDK_NGX_D3D12_EvaluateFeature");void**vue=(void**)GetProcAddress(ng,"derniere_couleur");
 if(!detour){const char*nm[]={"GetCapabilityParameters","AllocateParameters","DestroyParameters","CreateFeature","EvaluateFeature","ReleaseFeature"};
  auto*e=(uint8_t*)ev;DWORD o;VirtualProtect(e,16,PAGE_EXECUTE_READWRITE,&o);octet0=e[0];
  for(int i=0;i<6;i++)table[i+1]=(void*)GetProcAddress(ng,(std::string("NVSDK_NGX_D3D12_")+nm[i]).c_str());e[0]=0xE2;} // MinHook rejects this byte.
 HMODULE m=LoadLibraryW(detour?L"fumee_drift_detour.asi":L"fumee_drift_proper.asi");if(!m){printf("FAIL loading ASI %lu\n",GetLastError());return 1;}vise_host_api_v1 api{sizeof(api),1,1,nullptr,lg,rt,ut,cap,ru,ut,inv,ii,resol};vise_plugin_info_v1 inf{sizeof inf};auto st=((vise_plugin_entry_fn)GetProcAddress(m,"vise_plugin_init"))(&api,&inf);DIRE(st==VISE_OK&&tickfn,"plugin loads");Sleep(900);if(!detour){auto*e=(uint8_t*)ev;e[0]=octet0;ev=nullptr;}
 auto evalue=[&](void*a_,const void*b_,void*c_,void*d_){return detour?ev(a_,b_,c_,d_):((unsigned(*)(void*,const void*,void*,void*))table[5])(a_,b_,c_,d_);};
 void*vt[17]{};vt[1]=(void*)sr;vt[0]=(void*)sr;vt[8]=(void*)gr;vt[9]=(void*)gr;vt[12]=(void*)gu;Params pa{vt};float a[16],b[16];pa.r={{"Color",col.Get()},{"Depth",dep.Get()},{"Output",out.Get()},{"WorldToViewMatrix",a},{"ViewToClipMatrix",b}};pa.u={{"DLSS.Render.Subrect.Dimensions.Width",W},{"DLSS.Render.Subrect.Dimensions.Height",H}};
 HANDLE evn=CreateEvent(0,0,0,0);pos={3000,5000,20.55f};int fume=0,fdroit=0,fpause=0;bool rest=true,vanavant=false;double cpu=0;
 auto image=[&](int n,bool tk){campos=pos+av*-7.f+V{0,0,2};V f=av,r{av.y,-av.x,0},u{0,0,1};float mv[16]={r.x,u.x,f.x,0,r.y,u.y,f.y,0,r.z,u.z,f.z,0,-dot(r,campos),-dot(u,campos),-dot(f,campos),1};memcpy(a,mv,64);float py=2.2f,ne=.1f,fr=9000;float mc[16]={py*H/W,0,0,0,0,py,0,0,0,0,-ne/(fr-ne),1,0,0,ne*fr/(fr-ne),0};memcpy(b,mc,64);
  if(tk)tickfn(nullptr,1/60.);evalue(l.Get(),(void*)1,&pa,nullptr);if(pa.r["Color"]!=col.Get())rest=false;l->Close();ID3D12CommandList*ls[]={l.Get()};q->ExecuteCommandLists(1,ls);q->Signal(fe.Get(),++fv);fe->SetEventOnCompletion(fv,evn);WaitForSingleObject(evn,INFINITE);al->Reset();l->Reset(al.Get(),nullptr);Sleep(8);return *vue!=col.Get();};
 av={0,1,0};for(int i=0;i<120;i++){vit={0,20,0};pos=pos+vit*(1/60.f);if(i<1&&!remplace.empty())vanavant=true;fdroit+=image(i,true);}
 DIRE(fdroit==0,"straight driving leaves the game image unchanged");DIRE(refusos==0&&compte["ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME"]==4,"all four wheels found");DIRE(remplace.empty(),"stock smoke stays active until the first smoke frame");
 for(int i=0;i<150;i++){float c=i/60.f*.6f;vit={-std::sin(c)*13,std::cos(c)*13,0};av={-std::sin(c+.6f),std::cos(c+.6f),0};pos=pos+vit*(1/60.f);fume+=image(i,true);}
 {std::string j;FILE*f=fopen("fumee_drift.log","rb");char b[8192];size_t k;while(f&&(k=fread(b,1,sizeof b,f))>0)j.append(b,k);if(f)fclose(f);auto p=j.find("Smoke engine ready"),o=j.find("Stock tire smoke disabled");DIRE(p!=j.npos&&o!=j.npos&&p<o,"engine ready before stock override");}DIRE(!vanavant&&remplace.size()==6,"six stock effects replaced after initialization");
 printf("      %d of 150 frames with smoke\n",fume);DIRE(fume>130,"drifting sends the smoke composite to DLSS");DIRE(rest,"original texture restored");
 for(int i=0;i<60;i++)fpause+=image(i,false);DIRE(fpause==60,"pause preserves smoke");
 dedans=false;int ap=0;for(int i=0;i<60;i++)ap+=image(i,true);DIRE(ap>50,"smoke dissipates after leaving the car");
 pa.r.erase("WorldToViewMatrix");pa.r.erase("ViewToClipMatrix");Sleep(200);DIRE(image(0,true),"VISE camera fallback without DLSS matrices");auto d2=pa.r["Depth"];pa.r.erase("Depth");DIRE(!image(0,true),"missing depth passes through");pa.r["Depth"]=d2;
 for(auto&s:absents){printf("FAIL missing native : %s\n",s.c_str());rate++;}
 auto fi=(vise_plugin_shutdown_fn)GetProcAddress(m,"vise_plugin_shutdown");fi(&api);evalue(l.Get(),(void*)1,&pa,nullptr);DIRE(*vue==col.Get(),"clean shutdown");
 ComPtr<ID3D12InfoQueue> iq;int e=0;if(SUCCEEDED(dev.As(&iq)))for(UINT64 i=0;i<iq->GetNumStoredMessages();i++){SIZE_T sz=0;iq->GetMessage(i,nullptr,&sz);std::vector<char> bb(sz);auto*mm=(D3D12_MESSAGE*)bb.data();iq->GetMessage(i,mm,&sz);if(mm->Severity<=D3D12_MESSAGE_SEVERITY_ERROR&&e++<5)printf("VALIDATION %s\n",mm->pDescription);}DIRE(e==0,"no Direct3D errors");printf(rate?"\n%d FAIL(S)\n":"\nALL TESTS PASSED\n",rate);fflush(stdout);ExitProcess(rate);}
