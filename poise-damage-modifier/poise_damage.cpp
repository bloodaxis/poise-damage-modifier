#include <windows.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <cstring>
#include "../shared/mod_settings_api.h"
#include "../shared/game_scan.h"
#include "../shared/mod_common.h"

namespace {
constexpr uint32_t effect_ids[2]{100620,100621};
constexpr uintptr_t sa_attack_power_rate_offset=820;
constexpr uint32_t effect_row_size=912;
HMODULE self=nullptr;
// Address of the SoloParamRepository pointer, resolved by signature.
uintptr_t param_repository=0;
wchar_t ini_path[32768]{};
SRWLOCK rate_lock=SRWLOCK_INIT;
uintptr_t rate_addresses[2]{};
float configured_rate=1;

mod::StatusLog status;
void report(const char* state,const char* detail){
    status.set("Poise damage",state,mod::Text("Multiplier=%g",double(configured_rate)),"%s",detail);
}
using mod::read;
bool write_rate(uintptr_t address,float value){
    // The caller has validated this address as saAttackPowerRate in one of the
    // two intended SpEffectParam rows.
    return mod::write(address,value);
}
bool supported_game(){
    game_scan::Module game;
    return game_scan::open_game(game)&&(param_repository=game_scan::param_repository(game))!=0;
}
// saAttackPowerRate of rows 100620/100621; both or neither.
bool find_effect_rates(uintptr_t (&addresses)[2]){
    addresses[0]=addresses[1]=0;
    mod::ParamTable table;
    if(mod::find_param_table(param_repository,L"SpEffectParam","SP_EFFECT_PARAM_ST",effect_row_size,table)!=mod::Probe::found)
        return false;
    for(int i=0;i<2;++i){
        const uintptr_t row=mod::param_row(table,effect_ids[i]);
        float current=0;
        if(!row||!read(row+sa_attack_power_rate_offset,current)||!std::isfinite(current)||current<0||current>100)return false;
        addresses[i]=row+sa_attack_power_rate_offset;
    }
    return true;
}
bool valid_rate(double value){return std::isfinite(value)&&value>=0&&value<=100;}
bool write_both(const uintptr_t (&addresses)[2],float value,float (&previous)[2]){
    if(!read(addresses[0],previous[0])||!read(addresses[1],previous[1]))return false;
    if(!write_rate(addresses[0],value))return false;
    if(write_rate(addresses[1],value))return true;
    write_rate(addresses[0],previous[0]);
    return false;
}
int MMS_CALL apply_menu_rate(void*,double value){
    if(!valid_rate(value))return 0;
    AcquireSRWLockExclusive(&rate_lock);
    uintptr_t addresses[2]{rate_addresses[0],rate_addresses[1]};
    if((!addresses[0]||!addresses[1])&&!find_effect_rates(addresses)){
        ReleaseSRWLockExclusive(&rate_lock);return 0;
    }
    float previous[2]{};
    float next=static_cast<float>(value);
    wchar_t text[64]{};swprintf(text,64,L"%.9g",value);
    if(!write_both(addresses,next,previous)){
        ReleaseSRWLockExclusive(&rate_lock);return 0;
    }
    if(!WritePrivateProfileStringW(L"PoiseDamage",L"Multiplier",text,ini_path)){
        write_rate(addresses[0],previous[0]);write_rate(addresses[1],previous[1]);
        ReleaseSRWLockExclusive(&rate_lock);return 0;
    }
    configured_rate=next;rate_addresses[0]=addresses[0];rate_addresses[1]=addresses[1];
    ReleaseSRWLockExclusive(&rate_lock);
    report("ON","worked: SpEffect 100620/100621 poise damage rate set");
    return 1;
}
DWORD WINAPI connect_menu(void*){
    status.set("Settings menu","ON","","waiting for Mod Settings Menu");
    mod::Menu menu;
    if(!mod::wait_for_menu(menu)){status.set("Settings menu","OFF","","not found; INI values used");return 0;}
    MMS_Setting setting{sizeof(MMS_Setting),"poise-damage-modifier","multiplier",
        L"Poise Damage",L"Multiplies the poise damage by this value.",
        0,100,1,configured_rate,apply_menu_rate,nullptr};
    if(mod::register_setting(menu,setting)){
        mod::set_mod_title(menu,"poise-damage-modifier",L"Poise Damage Modifier");
        status.set("Settings menu","ON","","worked: setting registered");
    } else status.set("Settings menu","FAIL","","FAILED: registration rejected");
    return 0;
}
DWORD WINAPI apply_at_launch(void*){
    report("ON","waiting for game params");
    bool written=false;
    const mod::Probe result=mod::wait_for([&]{
        AcquireSRWLockExclusive(&rate_lock);
        uintptr_t addresses[2]{};
        mod::Probe probe=mod::Probe::waiting;
        if(find_effect_rates(addresses)){
            float original[2]{};
            written=write_both(addresses,configured_rate,original);
            if(written){rate_addresses[0]=addresses[0];rate_addresses[1]=addresses[1];}
            probe=mod::Probe::found;
        }
        ReleaseSRWLockExclusive(&rate_lock);
        return probe;
    });
    if(result!=mod::Probe::found)report("FAIL","FAILED: SpEffectParam rows 100620/100621 not available");
    else if(!written)report("FAIL","FAILED: param write rejected");
    else report("ON","worked: SpEffect 100620/100621 poise damage rate set");
    return 0;
}
DWORD WINAPI start(void*){
    if(!mod::companion_path(self,L".ini",ini_path)||!status.open(self,"Poise Damage Modifier v2.2"))return 0;
    double value=1;
    if(!mod::read_number(ini_path,L"PoiseDamage",L"Multiplier",L"1",0,100,value)){
        status.set("Poise damage","FAIL","Multiplier (invalid)","FAILED: expected 0 through 100");return 0;
    }
    configured_rate=static_cast<float>(value);
    if(!GetPrivateProfileIntW(L"PoiseDamage",L"Enabled",1,ini_path)){
        status.set("Poise damage","OFF","Enabled=0","off");return 0;
    }
    if(!supported_game()){report("FAIL","FAILED: game params not found");return 0;}
    HANDLE write_thread=CreateThread(nullptr,0,apply_at_launch,nullptr,0,nullptr);
    if(write_thread)CloseHandle(write_thread);
    else report("FAIL","FAILED: could not start");
    HANDLE menu_thread=CreateThread(nullptr,0,connect_menu,nullptr,0,nullptr);
    if(menu_thread)CloseHandle(menu_thread);
    return 0;
}
}

BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){
        self=module;DisableThreadLibraryCalls(module);
        HANDLE thread=CreateThread(nullptr,0,start,nullptr,0,nullptr);
        if(thread)CloseHandle(thread);
    }
    return TRUE;
}
