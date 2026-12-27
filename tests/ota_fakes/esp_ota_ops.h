#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using esp_err_t=int;
using esp_ota_handle_t=int;
constexpr int ESP_OK=0, ESP_FAIL=-1, OTA_WITH_SEQUENTIAL_WRITES=-1;
struct esp_partition_t { size_t size=3*1024*1024; };
inline esp_partition_t running, destination;
inline bool began=false, activated=false, aborted=false, validImage=true, enabled=true;
inline uint32_t now=0;
inline uint32_t millis(){return now;}
struct httpd_req_t {
    size_t content_len=0, offset=0;
    std::vector<uint8_t> bytes;
    std::map<std::string,std::string> headers;
    std::string status, result;
    bool cookie=true, origin=true, interrupt=false, expire=false;
};
inline const esp_partition_t* esp_ota_get_next_update_partition(void*){return &destination;}
inline const esp_partition_t* esp_ota_get_running_partition(){return &running;}
inline int esp_ota_begin(const esp_partition_t*,int,int* h){began=true;*h=1;return ESP_OK;}
inline int esp_ota_write(int,const void*,size_t){return ESP_OK;}
inline int esp_ota_end(int){return validImage?ESP_OK:ESP_FAIL;}
inline int esp_ota_abort(int){aborted=true;return ESP_OK;}
inline int esp_ota_set_boot_partition(const esp_partition_t*){activated=true;return ESP_OK;}
inline int httpd_req_get_hdr_value_str(httpd_req_t* r,const char* k,char* out,size_t cap){
    auto it=r->headers.find(k);if(it==r->headers.end()||it->second.size()>=cap)return ESP_FAIL;
    strcpy(out,it->second.c_str());return ESP_OK;
}
inline int httpd_req_recv(httpd_req_t* r,char* out,size_t size){
    if(r->interrupt)return -1;
    if(r->expire)enabled=false;
    const size_t n=std::min(size,r->bytes.size()-r->offset);
    memcpy(out,r->bytes.data()+r->offset,n);r->offset+=n;return int(n);
}
inline int httpd_resp_set_hdr(httpd_req_t*,const char*,const char*){return ESP_OK;}
namespace bfcs { constexpr int RobotCount=4; }
namespace gateway {
struct Session {int user=0;};
struct Robot {int owner=-1;};
struct Core {
    Session sessions[1]; Robot robots[4]; bool demoActive=false, online=false;
    int findToken(const char*,uint32_t){return enabled?0:-1;}
    bool healthy(int,uint32_t){return online;}
};
struct State {Core core;std::atomic<bool> ready{true},fault{false},updating{false};std::atomic<uint32_t> rebootAt{0};} state;
struct Guard {};
inline bool cookieToken(httpd_req_t* r,char* t){strcpy(t,"test");return r->cookie;}
inline bool sameOrigin(httpd_req_t* r){return r->origin;}
inline bool same(const char* a,const char* b){return !strcmp(a,b);}
inline int response(httpd_req_t* r,const char* s,const char* message){r->status=s;r->result=message;return ESP_OK;}
}
