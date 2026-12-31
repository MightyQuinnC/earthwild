"""Diagnostic-only temporary joins must never replace a saved credential."""
from pathlib import Path
import ast,subprocess,tempfile
root=Path(__file__).resolve().parents[1];source=(root/'runtime/network.cpp').read_text()
def take(name):
 a=source.index(name);b=source.index('{',a);d=1;c=b+1
 while d:d+=(source[c]=='{')-(source[c]=='}');c+=1
 return source[a:c]
# Reuse only the deterministic SDK fixture string; never execute its test runner.
tree=ast.parse((root/'tests/radio_power_tests.py').read_text())
prefix=next(ast.literal_eval(n.value) for n in tree.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name)and t.id=='code' for t in n.targets))
prefix=prefix.replace('WifiBook savedWifi;','''WifiBook savedWifi;const WifiCredential* credentialProbe=nullptr;WifiProbeStatus credentialProbeStatus;
WifiCredential retainedLegacy;bool retainedLegacyExists=false,legacyVerified=false,legacyAdoptionPending=false,legacyAdopted=false;
std::uint32_t legacyVerifiedRevision=0;unsigned legacyVerifiedEpoch=0;std::atomic<unsigned> eventStackMinimum{~0u};
std::array<WifiApStatus,maxSavedWifi> savedApStatus{};std::uint32_t savedApRevision=~std::uint32_t(0);
struct PrivateSavedAp{std::uint8_t savedIndex=0,channel=0,bssid[6]{};};std::array<PrivateSavedAp,32> privateSavedAps{};unsigned privateSavedApCount=0;const std::uint8_t* pinnedProbeBssid=nullptr;std::uint8_t pinnedProbeChannel=0;
struct wifi_ap_record_t{unsigned char ssid[33]{},bssid[6]{};unsigned char primary=0,authmode=0,pairwise_cipher=0,group_cipher=0;std::int8_t rssi=-127;};
struct wifi_config_t{struct{unsigned char ssid[32]{},password[64]{},bssid[6]{};unsigned scan_method=0,sort_method=0,channel=0,failure_retry_cnt=0,sae_pwe_h2e=0;bool bssid_set=false;struct{unsigned authmode=0;}threshold;}sta;};
constexpr unsigned WIFI_ALL_CHANNEL_SCAN=1,WIFI_CONNECT_AP_BY_SIGNAL=1,WPA3_SAE_PWE_BOTH=2,WIFI_AUTH_WPA2_PSK=3,WIFI_AUTH_OPEN=0,WIFI_IF_STA=0;
struct ProbeBackend{std::vector<std::uint8_t> slots[2];bool failCommit=false;unsigned writes=0;bool read(unsigned i,std::vector<std::uint8_t>& out){out=slots[i];return !out.empty();}bool write(unsigned i,const std::vector<std::uint8_t>& bytes){++writes;slots[i]=bytes;return true;}bool commit();}probeBackend;
WifiJournal<ProbeBackend> wifiJournal(probeBackend);
''')
prefix=prefix.replace('CheckUpdate,InstallUpdate};','CheckUpdate,InstallUpdate,Probe,ProbeLegacy,AdoptLegacy,ProbeSavedAp};')
prefix=prefix.replace('bool hidden=false,preferred=false,automatic=false;};','bool hidden=false,preferred=false,automatic=false;std::uint8_t probeBssid[6]{},probeChannel=0;std::uint32_t probeRevision=0;};')
prefix=prefix.replace('std::string chosen;','bool probeSucceeds=false,cancelDuringJoin=false,silentJoin=false;unsigned configCalls=0;std::string observedPassword;wifi_config_t observedConfig;std::string chosen;')
prefix=prefix.replace('joinFailed=routerFailure||chosen=="Bad";connectAt=!joinFailed?clockUs+300000:-1;','joinFailed=(routerFailure||chosen=="Bad"||!probeSucceeds)&&!silentJoin;disconnectReason=joinFailed?15:0;connectAt=!joinFailed&&!silentJoin?clockUs+300000:-1;')
prefix=prefix.replace('bool configureStation(const WifiCredential& profile){chosen=profile.ssid;return true;}','int esp_wifi_set_config(unsigned,const wifi_config_t* cfg){observedConfig=*cfg;chosen.assign(reinterpret_cast<const char*>(cfg->sta.ssid),strnlen(reinterpret_cast<const char*>(cfg->sta.ssid),32));observedPassword.assign(reinterpret_cast<const char*>(cfg->sta.password),strnlen(reinterpret_cast<const char*>(cfg->sta.password),64));++configCalls;return ESP_OK;}')
prefix=prefix.replace('clockUs+=ticks*1000;','clockUs+=ticks*1000;if(cancelDuringJoin&&clockUs>=150000)network_set_enabled(false);')
functions=['bool enqueueWifi(', 'bool configureStation(', 'void applyRadioPower()', 'bool stopRadio()', 'void finishWorker()', 'bool claimWorker()', 'bool connectSaved()', 'bool network_set_enabled(', 'void captureSavedApMetadata(', 'WifiApStatus network_saved_ap_status(', 'void captureLegacyCredential(', 'bool legacyProofValid()', 'bool runCredentialProbe(', 'bool runLegacyCredentialProbe()', 'bool runSavedApCredentialProbe(', 'bool adoptVerifiedLegacy()', 'WifiProbeStatus network_probe_status()', 'bool network_probe_credentials(', 'bool network_probe_saved_ap(', 'WifiLegacyStatus network_legacy_status()', 'bool network_probe_legacy_credentials()', 'bool network_adopt_verified_legacy()']
code=prefix+'\nbool ProbeBackend::commit(){assert(worker);return !failCommit;}\n'+'\n'.join(take(n) for n in functions)+r'''
int exerciseProbe(){
 assert(savedWifi.save("Known","persisted-key8",false,true));savedRevision=9;status.configured=true;status.update=UpdateStage::Idle;const auto original=encodeWifiBook(savedWifi,77);const auto originalRevision=savedRevision;
 assert(!network_probe_credentials("Unknown","candidate-key8",false)&&commands.empty());assert(!network_probe_credentials("Known","bad",false)&&commands.empty());
 updateActivity.begin(1);assert(!network_probe_credentials("Known","candidate-key8",false)&&commands.empty());updateActivity.finish(2);
 worker=true;assert(network_probe_credentials("Known","candidate-key8",false));assert(network_probe_status().pending&&!network_probe_status().finished&&!configCalls);assert(!claimWorker()&&!configCalls);assert(!network_probe_credentials("Known","another-key8",false));worker=false;
 auto command=commands.front();commands.erase(commands.begin());assert(command.kind==WifiCommandKind::Probe);assert(claimWorker());probeSucceeds=false;assert(!runCredentialProbe(command));finishWorker();assert(!credentialProbe&&network_probe_status().finished&&!network_probe_status().pending&&!network_probe_status().connected);assert(observedPassword=="candidate-key8"&&encodeWifiBook(savedWifi,77)==original&&savedRevision==originalRevision);
 status.connected=true;assert(!network_probe_status().connected);status.connected=false;connectAt=-1;
 const std::string candidate(64,'b');assert(network_probe_credentials("Known",candidate.c_str(),true));command=commands.front();commands.clear();assert(claimWorker());probeSucceeds=true;status.connected=true;const auto priorConnects=connectCalls;assert(runCredentialProbe(command)&&connectCalls>priorConnects);finishWorker();assert(!credentialProbe&&network_probe_status().connected&&network_probe_status().finished&&network_probe_status().id==2&&observedPassword==candidate);assert(encodeWifiBook(savedWifi,77)==original&&savedRevision==originalRevision);
 // Off before execution cancels without touching the driver or saved book.
 assert(network_probe_credentials("Known","candidate-key8",false));command=commands.front();commands.clear();assert(network_set_enabled(false));const auto priorConfigs=configCalls;assert(claimWorker());assert(!runCredentialProbe(command)&&configCalls==priorConfigs);finishWorker();assert(!network_probe_status().connected&&!credentialProbe&&encodeWifiBook(savedWifi,77)==original);
 // Off during a fresh join cancels through the same manager epoch/power checks.
 assert(network_probe_credentials("Known","candidate-key8",false));command=commands.front();commands.clear();assert(claimWorker());clockUs=0;connectAt=-1;status.connected=false;cancelDuringJoin=true;assert(!runCredentialProbe(command));cancelDuringJoin=false;finishWorker();assert(!network_probe_status().connected&&!credentialProbe&&encodeWifiBook(savedWifi,77)==original&&savedRevision==originalRevision);
 puts("PASS diagnostic temporary probe: only existing SSID, queued ownership, fresh IP verification, success/failure/Off leaves saved608-byte book and revision unchanged,64hex candidate, latched result and no NVS calls");return 0;
}
int exerciseLegacy(){
 commands.clear();status.connected=false;connectAt=-1;probeSucceeds=false;credentialProbeStatus={};savedWifi={};assert(savedWifi.save("Known","persisted-key8",true,false)&&savedWifi.save("Other","other-key88",false,true));savedRevision=20;const auto original=encodeWifiBook(savedWifi,7);const auto originalRevision=savedRevision;
 captureLegacyCredential(nullptr);auto meta=network_legacy_status();assert(!meta.exists&&!meta.sameSavedSsid&&!meta.validFormat&&!meta.equalsSavedSecret&&!meta.verified&&!network_probe_legacy_credentials()&&!network_adopt_verified_legacy()&&commands.empty());
 wifi_config_t cfg{};std::memcpy(cfg.sta.ssid,"Unknown",7);std::memcpy(cfg.sta.password,"valid-key8",10);captureLegacyCredential(&cfg);meta=network_legacy_status();assert(meta.exists&&!meta.sameSavedSsid&&meta.validFormat&&!network_probe_legacy_credentials());
 cfg={};std::memcpy(cfg.sta.ssid,"Known",5);std::memcpy(cfg.sta.password,"bad",3);captureLegacyCredential(&cfg);meta=network_legacy_status();assert(meta.sameSavedSsid&&!meta.validFormat&&!network_probe_legacy_credentials());
 cfg={};std::memcpy(cfg.sta.ssid,"Known",5);std::memcpy(cfg.sta.password,"persisted-key8",14);captureLegacyCredential(&cfg);meta=network_legacy_status();assert(meta.validFormat&&meta.equalsSavedSecret&&!network_probe_legacy_credentials()&&commands.empty());
 cfg={};std::memcpy(cfg.sta.ssid,"Known",5);std::memcpy(cfg.sta.password,"retained-key8",13);captureLegacyCredential(&cfg);meta=network_legacy_status();assert(meta.exists&&meta.sameSavedSsid&&meta.validFormat&&!meta.equalsSavedSecret&&!meta.verified&&!network_adopt_verified_legacy());
 assert(network_probe_legacy_credentials()&&commands.back().kind==WifiCommandKind::ProbeLegacy&&commands.back().password[0]==0);commands.clear();assert(claimWorker());assert(!runLegacyCredentialProbe());finishWorker();assert(!network_legacy_status().verified&&!network_adopt_verified_legacy()&&encodeWifiBook(savedWifi,7)==original&&!probeBackend.writes&&savedRevision==originalRevision);
 // A successful retained-secret probe is read-only until the separate adopt.
 assert(network_probe_legacy_credentials());commands.clear();probeSucceeds=true;assert(claimWorker());const auto before=configCalls;assert(runLegacyCredentialProbe()&&configCalls==before+1);finishWorker();assert(observedPassword=="retained-key8"&&network_legacy_status().verified&&encodeWifiBook(savedWifi,7)==original&&!probeBackend.writes&&savedRevision==originalRevision);
 assert(network_adopt_verified_legacy()&&commands.back().kind==WifiCommandKind::AdoptLegacy&&commands.back().password[0]==0);commands.clear();assert(!network_probe_credentials("Known","another-key8",false));assert(claimWorker());probeBackend.failCommit=true;assert(!adoptVerifiedLegacy());finishWorker();assert(encodeWifiBook(savedWifi,7)==original&&savedRevision==originalRevision&&!network_legacy_status().adoptionPending);
 probeBackend.failCommit=false;assert(network_adopt_verified_legacy());commands.clear();assert(claimWorker());assert(adoptVerifiedLegacy());finishWorker();meta=network_legacy_status();assert(meta.adopted&&!meta.verified&&meta.equalsSavedSecret&&!meta.adoptionPending&&!network_probe_legacy_credentials());assert(!std::strcmp(savedWifi.rows[0].password,"retained-key8")&&savedWifi.rows[0].hidden&&savedWifi.preferred==1&&savedWifi.count==2&&!std::strcmp(savedWifi.rows[1].password,"other-key88")&&savedRevision==originalRevision+1);WifiBook persisted;assert(wifiJournal.load(persisted)&&encodeWifiBook(persisted,1)==encodeWifiBook(savedWifi,1));
 // Proof is invalid after OFF, new requests, or a book revision change.
 cfg={};std::memcpy(cfg.sta.ssid,"Known",5);std::memset(cfg.sta.password,'b',64);captureLegacyCredential(&cfg);assert(network_legacy_status().validFormat);assert(network_probe_legacy_credentials());commands.clear();assert(claimWorker());assert(runLegacyCredentialProbe());finishWorker();assert(network_legacy_status().verified);assert(network_set_enabled(false));assert(!network_adopt_verified_legacy());
 assert(network_probe_legacy_credentials());commands.clear();assert(claimWorker());assert(runLegacyCredentialProbe());finishWorker();++savedRevision;assert(!network_adopt_verified_legacy());
 assert(network_probe_legacy_credentials());commands.clear();assert(claimWorker());assert(runLegacyCredentialProbe());finishWorker();assert(network_probe_credentials("Known","unverified-key8",false)&&!network_legacy_status().verified);commands.clear();credentialProbeStatus.pending=false;
 assert(network_probe_legacy_credentials());commands.clear();assert(network_set_enabled(false));const auto calls=configCalls;assert(claimWorker());assert(!runLegacyCredentialProbe());finishWorker();assert(configCalls==calls&&!network_legacy_status().verified);
 eventStackMinimum=3072;assert(network_legacy_status().eventStackMinimum==3072);captureLegacyCredential(nullptr);assert(!network_legacy_status().exists&&!retainedLegacy.password[0]);
 puts("PASS retained SDK credential: metadata only; absent/unknown/invalid/identical never probed; fresh successful IP required for separately queued adoption; failed probe/commit/Off/revision changes preserve book; successful journal adoption preserves other profiles/preference/hidden;64hex and cleanup");return 0;
}
int exerciseApMetadata(){
 savedWifi={};assert(savedWifi.save("Known","synthetic-secret",false,true)&&savedWifi.save("Other","other-key8",false,false));++savedRevision;
 assert(!network_saved_ap_status(0).visible&&!network_saved_ap_status(255).visible);
 wifi_ap_record_t records[32]{};
 for(unsigned i=0;i<32;++i){std::snprintf(reinterpret_cast<char*>(records[i].ssid),33,"Unrelated%u",i);records[i].rssi=-20;}
 auto ap=[&](unsigned i,const char* ssid,int rssi,unsigned channel,unsigned auth,unsigned pair,unsigned group){auto& row=records[i];std::strcpy(reinterpret_cast<char*>(row.ssid),ssid);row.rssi=rssi;row.primary=channel;row.authmode=auth;row.pairwise_cipher=pair;row.group_cipher=group;};
 ap(20,"Known",-70,1,5,2,2);ap(24,"Other",-55,6,7,4,4);ap(25,"Known",-45,11,3,4,2);ap(31,"Known",-80,3,6,4,4);
 captureSavedApMetadata(records,32,true);auto known=network_saved_ap_status(0),other=network_saved_ap_status(1);
 assert(known.visible&&known.matchCount==3&&known.rssi==-45&&known.channel==11&&known.authmode==3&&known.pairwise==4&&known.group==2);assert(other.visible&&other.matchCount==1&&other.rssi==-55&&other.channel==6&&other.authmode==7&&other.pairwise==4&&other.group==4);
 // A changed saved-book index never returns another profile's stale AP data.
 assert(savedWifi.forget("Known"));++savedRevision;assert(!network_saved_ap_status(0).visible);captureSavedApMetadata(records,32,true);assert(network_saved_ap_status(0).authmode==7);
 captureSavedApMetadata(records,32,false);assert(!network_saved_ap_status(0).visible&&!network_saved_ap_status(0).matchCount&&network_saved_ap_status(0).rssi==-127);captureSavedApMetadata(records,0,true);assert(!network_saved_ap_status(0).visible);
 puts("PASS diagnostic AP metadata: all32 scan rows before UI truncation, strongest match plus count/auth/ciphers/channel/RSSI, stale saved-index invalidation, absent/failed/empty scan clearing, no names or BSSIDs returned");return 0;
}
int exerciseSavedApProbe(){
 commands.clear();credentialProbeStatus={};status.connected=false;connectAt=-1;savedWifi={};assert(savedWifi.save("Known","saved-secret8",false,true)&&savedWifi.save("Other","other-secret8",false,false));++savedRevision;const auto original=encodeWifiBook(savedWifi,77);const auto originalRevision=savedRevision,writes=probeBackend.writes;
 wifi_ap_record_t records[2]{};for(unsigned i=0;i<2;++i){std::strcpy(reinterpret_cast<char*>(records[i].ssid),"Known");records[i].bssid[0]=2;records[i].bssid[5]=i+1;records[i].primary=6;records[i].rssi=-40-i;records[i].authmode=3;records[i].pairwise_cipher=records[i].group_cipher=4;}
 captureSavedApMetadata(records,2,true);assert(network_saved_ap_status(0).matchCount==2&&!network_probe_saved_ap(2,0)&&!network_probe_saved_ap(0,2)&&!network_probe_saved_ap(1,0));
 worker=true;const auto before=configCalls;assert(network_probe_saved_ap(0,1)&&commands.size()==1&&commands[0].kind==WifiCommandKind::ProbeSavedAp&&!commands[0].password[0]);assert(!claimWorker()&&configCalls==before&&!network_probe_saved_ap(0,0));worker=false;
 auto command=commands.front();commands.clear();assert(command.probeBssid[5]==2&&command.probeChannel==6);std::swap(records[0],records[1]);captureSavedApMetadata(records,2,true);assert(claimWorker());probeSucceeds=false;assert(!runSavedApCredentialProbe(command));finishWorker();assert(observedConfig.sta.bssid_set&&observedConfig.sta.bssid[5]==2&&observedConfig.sta.channel==6&&observedConfig.sta.threshold.authmode==WIFI_AUTH_WPA2_PSK&&observedPassword=="saved-secret8"&&!credentialProbe&&!pinnedProbeBssid&&!pinnedProbeChannel&&!network_probe_status().connected&&network_probe_status().disconnectReason==15);
 assert(network_probe_saved_ap(0,1));command=commands.front();commands.clear();assert(command.probeBssid[5]==1);probeSucceeds=true;assert(claimWorker());assert(runSavedApCredentialProbe(command));finishWorker();assert(observedConfig.sta.bssid_set&&observedConfig.sta.bssid[5]==1&&network_probe_status().connected&&!network_probe_status().disconnectReason);
 // A silent AP is limited to one 15-second join, with no fallback to other APs.
 assert(network_probe_saved_ap(0,0));command=commands.front();commands.clear();assert(claimWorker());silentJoin=true;const auto start=clockUs;const auto connections=connectCalls;assert(!runSavedApCredentialProbe(command));silentJoin=false;finishWorker();assert(clockUs-start<=15100000&&connectCalls==connections+1);
 assert(network_probe_saved_ap(0,0));command=commands.front();commands.clear();++savedRevision;const auto unchanged=configCalls;assert(claimWorker());assert(!runSavedApCredentialProbe(command));finishWorker();assert(configCalls==unchanged&&!network_probe_saved_ap(0,0));captureSavedApMetadata(records,2,true);
 assert(network_probe_saved_ap(0,0));command=commands.front();commands.clear();assert(network_set_enabled(false));assert(claimWorker());assert(!runSavedApCredentialProbe(command));finishWorker();assert(configCalls==unchanged);
 assert(network_probe_saved_ap(0,0));command=commands.front();commands.clear();assert(claimWorker());clockUs=0;connectAt=-1;status.connected=false;cancelDuringJoin=true;assert(!runSavedApCredentialProbe(command));cancelDuringJoin=false;finishWorker();
 assert(encodeWifiBook(savedWifi,77)==original&&savedRevision==originalRevision+1&&probeBackend.writes==writes&&!credentialProbe&&!pinnedProbeBssid&&!pinnedProbeChannel);assert(network_set_enabled(true));WifiCredential normal=savedWifi.rows[0];assert(configureStation(normal)&&!observedConfig.sta.bssid_set&&observedConfig.sta.channel==0);
 for(unsigned i=0;i<8;++i)commands.push_back(WifiCommand{WifiCommandKind::Reconnect});assert(!network_probe_saved_ap(0,0)&&!network_probe_status().pending);commands.clear();
 puts("PASS AP-specific diagnostic: existing saved credential only, private stable BSSID/channel snapshot, queued ownership, one bounded join, unchanged security, no fallback/NVS/profile changes, success/failure/OFF/revision/queue/invalid-index handling, normal config unpinned afterward");return 0;
}
}
int main(){return hw::exerciseProbe()||hw::exerciseLegacy()||hw::exerciseApMetadata()||hw::exerciseSavedApProbe();}
'''
assert 'nvs_' not in take('bool runCredentialProbe(')
assert 'ESP_LOG' not in take('void event(') and 'wifiHeap' not in take('void event('),'SDK event task must not format logs or heap diagnostics'
assert 'nvs_' not in take('bool runSavedApCredentialProbe(') and 'wifiJournal' not in take('bool runSavedApCredentialProbe(')
assert 'WifiCommandKind::ProbeSavedAp){if(claimWorker()){runSavedApCredentialProbe(command);finishWorker();processed=true;}}' in source, 'AP probe must run through manager worker ownership'
assert take('void event(').index('captureSavedApMetadata(records,count,ok)')<take('void event(').index('WifiScan next'), 'AP metadata must consume the complete SDK result before UI truncation'
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'probe.cpp').write_text(code)
 subprocess.run(['clang++','-std=c++17','-DHW_USB_DIAGNOSTICS=1','-Wall','-Wextra','-Werror','-fsanitize=undefined','-I'+str(root/'runtime'),str(p/'probe.cpp'),'-o',str(p/'probe')],check=True)
 subprocess.run([str(p/'probe')],check=True)
 for api in ['network_probe_credentials','network_legacy_status','network_probe_legacy_credentials','network_adopt_verified_legacy','network_saved_ap_status','network_probe_saved_ap']:
  (p/'off.cpp').write_text('#include "network.hpp"\nint main(){auto p=&hw::'+api+';(void)p;}\n')
  for flags in [[],['-DHW_USB_DIAGNOSTICS=0']]:
   denied=subprocess.run(['clang++','-std=c++17',*flags,'-I'+str(root/'runtime'),'-c',str(p/'off.cpp'),'-o',str(p/'off.o')],capture_output=True)
   assert denied.returncode!=0,'Diagnostic API must not exist in production/macro0 headers'
 print('PASS probe API absent from production and explicit macro-OFF headers')
 usb=(root/'runtime/usb_diagnostics.cpp').read_text()
 def usb_take(name):
  a=usb.index(name);b=usb.index('{',a);depth=1;c=b+1
  while depth:depth+=(usb[c]=='{')-(usb[c]=='}');c+=1
  return usb[a:c]
 assert 'diagnosticIndex(request,"saved_index",6,savedIndex)&&diagnosticIndex(request,"ap_index",32,apIndex)' in usb_take('void command(')
 assert 'network_probe_saved_ap(savedIndex,apIndex)' in usb_take('void command(')
 index_code=r'''
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
struct cJSON{double valuedouble=0;bool number=false;};cJSON* selected=nullptr;
const cJSON* cJSON_GetObjectItemCaseSensitive(cJSON*,const char*){return selected;}
bool cJSON_IsNumber(const cJSON* item){return item&&item->number;}
'''+usb_take('bool diagnosticIndex(')+r'''
int main(){
 cJSON request,item;selected=&item;unsigned out=999;
 assert(!diagnosticIndex(&request,"saved_index",6,out)&&out==999);selected=nullptr;assert(!diagnosticIndex(&request,"saved_index",6,out));selected=&item;item.number=true;
 for(double invalid:{-1.0,0.5,5.999,6.0,32.0,2147483648.0,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}){item.valuedouble=invalid;assert(!diagnosticIndex(&request,"saved_index",6,out));}
 item.valuedouble=0;assert(diagnosticIndex(&request,"saved_index",6,out)&&out==0);item.valuedouble=5;assert(diagnosticIndex(&request,"saved_index",6,out)&&out==5);item.valuedouble=31;assert(diagnosticIndex(&request,"ap_index",32,out)&&out==31);item.valuedouble=32;assert(!diagnosticIndex(&request,"ap_index",32,out));
 puts("PASS USB AP-probe indices: integer-only numeric values, bounded saved/AP indices; missing/string/fraction/negative/NaN/infinity rejected");
}
'''
 index_code='#include <initializer_list>\n'+index_code
 (p/'indices.cpp').write_text(index_code)
 subprocess.run(['clang++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(p/'indices.cpp'),'-o',str(p/'indices')],check=True)
 subprocess.run([str(p/'indices')],check=True)
