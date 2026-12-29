// Mock DLSS records the input color texture.
#include <windows.h>
extern "C" __declspec(dllexport) void* derniere_couleur=nullptr; extern "C" __declspec(dllexport) int appels=0;
extern "C" __declspec(dllexport) __declspec(noinline) unsigned NVSDK_NGX_D3D12_EvaluateFeature(void*,const void*,void*p,void*){void*r=nullptr;((unsigned(***)(void*,const char*,void**))p)[0][9](p,"Color",&r);derniere_couleur=r;appels++;return 1;}
extern "C" __declspec(dllexport) __declspec(noinline) unsigned NVSDK_NGX_D3D12_GetCapabilityParameters(void*,void*){appels+=10;return 1;}
extern "C" __declspec(dllexport) __declspec(noinline) unsigned NVSDK_NGX_D3D12_AllocateParameters(void*,void*){appels+=11;return 1;}
extern "C" __declspec(dllexport) __declspec(noinline) unsigned NVSDK_NGX_D3D12_DestroyParameters(void*,void*){appels+=12;return 1;}
extern "C" __declspec(dllexport) __declspec(noinline) unsigned NVSDK_NGX_D3D12_CreateFeature(void*,void*){appels+=13;return 1;}
extern "C" __declspec(dllexport) __declspec(noinline) unsigned NVSDK_NGX_D3D12_ReleaseFeature(void*,void*){appels+=14;return 1;}
