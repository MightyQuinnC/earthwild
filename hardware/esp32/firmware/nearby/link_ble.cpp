#include "link_ble.hpp"
#include "hw_nearby.h"
#include "sdkconfig.h"
#if defined(CONFIG_HW_NEARBY_BLE) && CONFIG_HW_NEARBY_BLE
#include "nearby_protocol.hpp"
#include "esp_timer.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <mutex>
extern "C" {
#include "host/ble_hs.h"
#include "host/ble_gap.h"
#include "host/ble_gatt.h"
#include "host/ble_sm.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "os/os_mbuf.h"
}
namespace hw_link { namespace {
std::mutex lock;std::atomic<bool> enabled{false};Status view;void(*postControl)()=nullptr;
struct Found{Peer peer{};ble_addr_t address{};std::uint64_t seen=0;std::uint16_t selectedHash=0;};std::array<Found,8> found{};
std::uint32_t selected=0;bool pendingConfirm=false,confirmYes=false;std::uint8_t passkeyAction=0;
std::uint16_t connection=BLE_HS_CONN_HANDLE_NONE,valueHandle=0,remoteValue=0,remoteEnd=0,remoteCccd=0;
bool central=false,subscribed=false,encrypted=false,inflight=false,connecting=false;std::uint64_t connectingAt=0,lastSend=0;
std::vector<std::uint8_t> outgoing,incoming,received;std::size_t sent=0,sendCount=0;std::uint16_t txId=0,rxId=0;std::uint32_t rxTotal=0;
std::array<std::uint8_t,31> previousAdv{};bool haveAdv=false;std::uint8_t ownType=BLE_OWN_ADDR_RANDOM;
const ble_uuid128_t serviceUuid=BLE_UUID128_INIT(0xce,0xa6,0x10,0xe5,0xd7,0xdc,0xb0,0x8d,0x1a,0x4b,0xb2,0xc7,0x63,0x84,0xf1,0x59);
const ble_uuid128_t characteristicUuid=BLE_UUID128_INIT(0xcf,0xa6,0x10,0xe5,0xd7,0xdc,0xb0,0x8d,0x1a,0x4b,0xb2,0xc7,0x63,0x84,0xf1,0x59);
std::uint64_t now(){return esp_timer_get_time()/1000;}
void changed(Phase phase,const char* text){view.phase=phase;++view.revision;std::snprintf(view.detail,sizeof(view.detail),"%s",text);}
std::uint32_t get32(const std::uint8_t* p){return unsigned(p[0])|(unsigned(p[1])<<8)|(unsigned(p[2])<<16)|(unsigned(p[3])<<24);}
void put32(std::uint8_t* p,std::uint32_t n){for(unsigned i=0;i<4;++i)p[i]=n>>(i*8);}
void post(){if(postControl)postControl();}
void clearConnection(){connection=BLE_HS_CONN_HANDLE_NONE;remoteValue=remoteEnd=remoteCccd=0;subscribed=encrypted=inflight=connecting=false;outgoing.clear();incoming.clear();sent=0;rxTotal=0;view.encrypted=false;view.code=0;}
void ready(){view.encrypted=encrypted;if(encrypted&&subscribed){changed(Phase::Connected,"Secure Link connected.");view.central=central;}else if(view.phase!=Phase::Pairing)changed(Phase::Connecting,"Securing the connection...");}
void receivedChunk(const std::uint8_t* bytes,std::size_t length){
 if(!encrypted||length<11||bytes[0]!=0xe1)return;const unsigned id=bytes[1]|(unsigned(bytes[2])<<8);const auto total=get32(bytes+3),offset=get32(bytes+7);const auto count=length-11;
 if(!id||!total||total>kMaxMessage||!count||offset>total||count>total-offset)return;
 if(offset==0){if(!received.empty())return;incoming.clear();incoming.reserve(total);rxId=id;rxTotal=total;}
 if(id!=rxId||total!=rxTotal||offset!=incoming.size())return;
 incoming.insert(incoming.end(),bytes+11,bytes+length);if(incoming.size()==rxTotal){received.swap(incoming);incoming.clear();rxTotal=0;++view.revision;}
}
int access(std::uint16_t,std::uint16_t,ble_gatt_access_ctxt* context,void*){
 if(context->op!=BLE_GATT_ACCESS_OP_WRITE_CHR)return BLE_ATT_ERR_WRITE_NOT_PERMITTED;
 std::array<std::uint8_t,244> bytes{};const auto n=OS_MBUF_PKTLEN(context->om);if(n>bytes.size())return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
 if(os_mbuf_copydata(context->om,0,n,bytes.data()))return BLE_ATT_ERR_UNLIKELY;
 std::lock_guard<std::mutex> guard(lock);if(!enabled||!encrypted)return BLE_ATT_ERR_INSUFFICIENT_AUTHEN;receivedChunk(bytes.data(),n);return 0;
}
ble_gatt_chr_def characteristics[2]{};ble_gatt_svc_def services[2]{};
int onGap(ble_gap_event* event,void*);
int onSubscribe(std::uint16_t,const ble_gatt_error* error,ble_gatt_attr*,void*){std::lock_guard<std::mutex> guard(lock);if(error->status){changed(Phase::Failed,"Could not subscribe to the other Link.");return 0;}subscribed=true;ready();post();return 0;}
int onDescriptor(std::uint16_t conn,const ble_gatt_error* error,std::uint16_t,const ble_gatt_dsc* descriptor,void*){
 if(error->status==0&&descriptor&&ble_uuid_u16(&descriptor->uuid.u)==0x2902){remoteCccd=descriptor->handle;return 0;}
 if(error->status==BLE_HS_EDONE&&remoteCccd){const std::uint8_t value[]={2,0};ble_gattc_write_flat(conn,remoteCccd,value,sizeof(value),onSubscribe,nullptr);}return 0;
}
int onCharacteristic(std::uint16_t conn,const ble_gatt_error* error,const ble_gatt_chr* chr,void*){
 if(error->status==0&&chr&&ble_uuid_cmp(&chr->uuid.u,&characteristicUuid.u)==0)remoteValue=chr->val_handle;
 if(error->status==BLE_HS_EDONE&&remoteValue)ble_gattc_disc_all_dscs(conn,remoteValue,remoteEnd,onDescriptor,nullptr);return 0;
}
int onService(std::uint16_t conn,const ble_gatt_error* error,const ble_gatt_svc* service,void*){
 if(error->status==0&&service){remoteEnd=service->end_handle;ble_gattc_disc_all_chrs(conn,service->start_handle,service->end_handle,onCharacteristic,nullptr);}return 0;
}
int onWrite(std::uint16_t,const ble_gatt_error* error,ble_gatt_attr*,void*){std::lock_guard<std::mutex> guard(lock);inflight=false;if(error->status){changed(Phase::Disconnected,"Connection interrupted. Your saved trade is safe.");outgoing.clear();}else{sent+=sendCount;if(sent==outgoing.size()){outgoing.clear();sent=0;}lastSend=now();}post();return 0;}
int onGap(ble_gap_event* event,void*){
 if(event->type==BLE_GAP_EVENT_DISC&&enabled){const auto& packet=event->disc;if(packet.length_data!=31||packet.data[21]!=2)return 0;std::array<std::uint8_t,28> normalized{};std::memcpy(normalized.data(),packet.data,28);normalized[3]=24;normalized[21]=1;hearthwild_nearby::Packet parsed{};if(!hearthwild_nearby::parse(normalized.data(),normalized.size(),parsed))return 0;
  std::lock_guard<std::mutex> guard(lock);if(parsed.token==view.token)return 0;Found* slot=nullptr;for(auto& peer:found)if(peer.peer.token==parsed.token)slot=&peer;if(!slot)for(auto& peer:found)if(!peer.peer.token||now()-peer.seen>15000){slot=&peer;break;}if(!slot)return 0;
  *slot={{parsed.token,parsed.species,parsed.stage},packet.addr,now(),std::uint16_t(packet.data[28]|(unsigned(packet.data[29])<<8))};++view.revision;return 0;
 }
 if(event->type==BLE_GAP_EVENT_CONNECT){std::lock_guard<std::mutex> guard(lock);connecting=false;if(event->connect.status){changed(Phase::Searching,"Connection missed. Choose the other Link again.");haveAdv=false;return 0;}connection=event->connect.conn_handle;ble_gap_conn_desc desc{};if(ble_gap_conn_find(connection,&desc)){changed(Phase::Failed,"Connection information unavailable.");return 0;}central=desc.role==BLE_GAP_ROLE_MASTER;view.central=central;changed(Phase::Connecting,"Checking the other Link...");ble_gattc_exchange_mtu(connection,nullptr,nullptr);if(central){ble_gap_security_initiate(connection);ble_gattc_disc_svc_by_uuid(connection,&serviceUuid.u,onService,nullptr);}return 0;}
 if(event->type==BLE_GAP_EVENT_DISCONNECT){std::lock_guard<std::mutex> guard(lock);clearConnection();changed(enabled?Phase::Disconnected:Phase::Off,"Other Link disconnected. Pending trades stay safe.");haveAdv=false;return 0;}
 if(event->type==BLE_GAP_EVENT_PASSKEY_ACTION){std::lock_guard<std::mutex> guard(lock);passkeyAction=event->passkey.params.action;view.code=event->passkey.params.numcmp;changed(Phase::Pairing,"Compare the code on both watches.");return 0;}
 if(event->type==BLE_GAP_EVENT_ENC_CHANGE){std::lock_guard<std::mutex> guard(lock);ble_gap_conn_desc desc{};encrypted=!event->enc_change.status&&!ble_gap_conn_find(connection,&desc)&&desc.sec_state.encrypted;ready();return 0;}
 if(event->type==BLE_GAP_EVENT_SUBSCRIBE){std::lock_guard<std::mutex> guard(lock);subscribed=event->subscribe.cur_indicate;ready();return 0;}
 if(event->type==BLE_GAP_EVENT_NOTIFY_RX){const auto n=OS_MBUF_PKTLEN(event->notify_rx.om);std::array<std::uint8_t,244> bytes{};if(n>bytes.size()||os_mbuf_copydata(event->notify_rx.om,0,n,bytes.data()))return 0;std::lock_guard<std::mutex> guard(lock);receivedChunk(bytes.data(),n);return 0;}
 if(event->type==BLE_GAP_EVENT_NOTIFY_TX&&event->notify_tx.indication){std::lock_guard<std::mutex> guard(lock);inflight=false;if(event->notify_tx.status){changed(Phase::Disconnected,"Transfer interrupted. Reconnect to continue safely.");outgoing.clear();}else{sent+=sendCount;if(sent==outgoing.size()){outgoing.clear();sent=0;}lastSend=now();}post();return 0;}
 return 0;
}
}
bool start(){enabled=true;{std::lock_guard<std::mutex> guard(lock);selected=0;found={};previousAdv={};haveAdv=false;clearConnection();changed(Phase::Searching,"Choose the other player's Link on both watches.");}hw_nearby_set_enabled(true);post();return true;}
void stop(){enabled=false;post();hw_nearby_set_enabled(false);}
bool active(){return enabled;}
Status status(){std::lock_guard<std::mutex> guard(lock);return view;}
unsigned peers(Peer* out,unsigned cap){std::lock_guard<std::mutex> guard(lock);unsigned n=0;for(const auto& p:found)if(p.peer.token&&now()-p.seen<15000&&n<cap)out[n++]=p.peer;return n;}
bool select(std::uint32_t token){std::lock_guard<std::mutex> guard(lock);if(!enabled||connection!=BLE_HS_CONN_HANDLE_NONE)return false;for(const auto& p:found)if(p.peer.token==token&&now()-p.seen<15000){selected=token;view.peer=token;haveAdv=false;post();return true;}return false;}
bool confirm(bool yes){std::lock_guard<std::mutex> guard(lock);if(view.phase!=Phase::Pairing)return false;pendingConfirm=true;confirmYes=yes;post();return true;}
bool send(const std::vector<std::uint8_t>& message){std::lock_guard<std::mutex> guard(lock);if(view.phase!=Phase::Connected||!encrypted||message.empty()||message.size()>kMaxMessage||!outgoing.empty())return false;outgoing=message;sent=0;if(!++txId)++txId;post();return true;}
bool receive(std::vector<std::uint8_t>& out){std::lock_guard<std::mutex> guard(lock);if(received.empty())return false;out.swap(received);received.clear();return true;}
void host_init(void(*notify)()){
 postControl=notify;ble_svc_gap_init();ble_svc_gatt_init();ble_svc_gap_device_name_set("EarthWild Link");characteristics[0].uuid=&characteristicUuid.u;characteristics[0].access_cb=access;characteristics[0].flags=BLE_GATT_CHR_F_WRITE|BLE_GATT_CHR_F_INDICATE|BLE_GATT_CHR_F_WRITE_ENC|BLE_GATT_CHR_F_WRITE_AUTHEN;characteristics[0].val_handle=&valueHandle;
 services[0].type=BLE_GATT_SVC_TYPE_PRIMARY;services[0].uuid=&serviceUuid.u;services[0].characteristics=characteristics;ble_gatts_count_cfg(services);ble_gatts_add_svcs(services);
 ble_hs_cfg.sm_io_cap=BLE_HS_IO_DISPLAY_YESNO;ble_hs_cfg.sm_bonding=0;ble_hs_cfg.sm_mitm=1;ble_hs_cfg.sm_sc=1;
}
void host_synced(){std::lock_guard<std::mutex> guard(lock);haveAdv=false;}
void host_stop(){std::uint16_t handle;{std::lock_guard<std::mutex> guard(lock);handle=connection;clearConnection();changed(Phase::Off,"Bluetooth off.");}if(handle!=BLE_HS_CONN_HANDLE_NONE)ble_gap_terminate(handle,BLE_ERR_REM_USER_CONN_TERM);}
void host_tick(std::uint8_t addressType,std::uint32_t token,std::uint8_t species,std::uint8_t stage){
 ownType=addressType;std::array<std::uint8_t,244> chunk{};std::size_t chunkBytes=0;bool useCentral=false;std::uint16_t handle=BLE_HS_CONN_HANDLE_NONE,remote=0;bool approve=false,yes=false;std::uint8_t action=0;ble_addr_t connectAddress{};bool doConnect=false;
 {std::lock_guard<std::mutex> guard(lock);view.token=token;
  if(pendingConfirm){pendingConfirm=false;approve=true;yes=confirmYes;action=passkeyAction;handle=connection;}
  if(connection!=BLE_HS_CONN_HANDLE_NONE){
   if(view.phase==Phase::Connected&&!inflight&&!outgoing.empty()){const unsigned mtu=ble_att_mtu(connection);const unsigned room=std::min(244u,mtu>3?mtu-3:20u);if(room>11){sendCount=std::min<std::size_t>(room-11,outgoing.size()-sent);chunk[0]=0xe1;chunk[1]=txId;chunk[2]=txId>>8;put32(chunk.data()+3,outgoing.size());put32(chunk.data()+7,sent);std::memcpy(chunk.data()+11,outgoing.data()+sent,sendCount);chunkBytes=sendCount+11;handle=connection;useCentral=central;remote=remoteValue;inflight=true;}}
  }else if(!connecting){
   std::array<std::uint8_t,31> bytes{};hearthwild_nearby::encode({token,species,stage},bytes.data(),bytes.size());bytes[3]=27;bytes[21]=2;bytes[28]=selected;bytes[29]=selected>>8;bytes[30]=1;
   if(!haveAdv||bytes!=previousAdv||!ble_gap_adv_active()){if(ble_gap_adv_active())ble_gap_adv_stop();if(!ble_gap_adv_set_data(bytes.data(),bytes.size())){ble_gap_adv_params p{};p.conn_mode=BLE_GAP_CONN_MODE_UND;p.disc_mode=BLE_GAP_DISC_MODE_GEN;p.itvl_min=160;p.itvl_max=240;if(!ble_gap_adv_start(ownType,nullptr,BLE_HS_FOREVER,&p,onGap,nullptr)){previousAdv=bytes;haveAdv=true;}}}
   if(!ble_gap_disc_active()){ble_gap_disc_params scan{};scan.passive=1;scan.filter_duplicates=0;scan.itvl=64;scan.window=48;ble_gap_disc(ownType,5000,&scan,onGap,nullptr);}
   if(selected&&token<selected)for(const auto& p:found)if(p.peer.token==selected&&p.selectedHash==std::uint16_t(token)&&now()-p.seen<15000){connectAddress=p.address;doConnect=connecting=true;connectingAt=now();changed(Phase::Connecting,"Connecting to the selected Link...");break;}
  }else if(now()-connectingAt>30000){ble_gap_conn_cancel();connecting=false;selected=0;haveAdv=false;changed(Phase::Searching,"Connection timed out. Choose again.");}
 }
 if(approve&&handle!=BLE_HS_CONN_HANDLE_NONE){ble_sm_io io{};io.action=action;io.numcmp_accept=yes;ble_sm_inject_io(handle,&io);}
 if(doConnect){ble_gap_disc_cancel();ble_gap_adv_stop();ble_gap_conn_params params{};params.scan_itvl=64;params.scan_window=48;params.itvl_min=12;params.itvl_max=24;params.latency=0;params.supervision_timeout=300;const int rc=ble_gap_connect(ownType,&connectAddress,30000,&params,onGap,nullptr);if(rc){std::lock_guard<std::mutex> guard(lock);connecting=false;changed(Phase::Searching,"Could not connect. Try selecting again.");}}
 if(chunkBytes){auto* buffer=ble_hs_mbuf_from_flat(chunk.data(),chunkBytes);const int rc=useCentral?ble_gattc_write(handle,remote,buffer,onWrite,nullptr):ble_gatts_indicate_custom(handle,valueHandle,buffer);if(rc){std::lock_guard<std::mutex> guard(lock);inflight=false;changed(Phase::Disconnected,"Transfer stopped. Your trade remains recoverable.");}}
}
}
#else
namespace hw_link {bool start(){return false;}void stop(){}bool active(){return false;}Status status(){return {};}unsigned peers(Peer*,unsigned){return 0;}bool select(std::uint32_t){return false;}bool confirm(bool){return false;}bool send(const std::vector<std::uint8_t>&){return false;}bool receive(std::vector<std::uint8_t>&){return false;}void host_init(void(*)()){}void host_synced(){}void host_tick(std::uint8_t,std::uint32_t,std::uint8_t,std::uint8_t){}void host_stop(){}}
#endif
