#include "tusb.h"
#include "device/usbd_pvt.h"
static const uint8_t device[]={
 18,1,0,2,0xef,2,1,64,0xfe,0xca,0x11,0x40,0,2,1,2,0,1
};
static const uint8_t config[]={
 9,2,108,0,2,1,0,128,50,
 8,11,0,2,1,0,0,0,
 9,4,0,0,0,1,1,0,0,
 9,36,1,0,1,30,0,1,1,
 12,36,2,1,1,2,0,1,0,0,0,0,
 9,36,3,2,1,1,0,1,0,
 9,4,1,0,0,1,2,0,0,
 9,4,1,1,1,1,2,0,0,
 7,36,1,2,1,1,0,
 11,36,2,1,1,2,16,1,128,62,0,
 9,5,129,5,34,0,1,0,0,
 7,37,1,0,0,0,0
};
_Static_assert(sizeof config==108,"UAC1");
uint8_t const *tud_descriptor_device_cb(void){return device;}
uint8_t const *tud_descriptor_configuration_cb(uint8_t i){return i?NULL:config;}
uint16_t const *tud_descriptor_string_cb(uint8_t i,uint16_t lang){
    (void)lang;
    static uint16_t s[32];
    if(!i){s[0]=0x304;s[1]=0x409;return s;}
    if(i>2)return NULL;
    const char *p=i==1?"Pico Lab":"Pico INMP441 UAC1";
    unsigned n=0;
    while(*p)s[++n]=*p++;
    s[0]=0x300+2*(n+1);
    return s;
}
extern unsigned fill_packet(int16_t *);
static uint8_t alt;
static bool pending;
static int16_t packet[17] __attribute__((aligned(4)));
static void reset(uint8_t p){(void)p;alt=0;pending=false;}
static void init(void){reset(0);}
static uint16_t open_audio(uint8_t p,const tusb_desc_interface_t *it,uint16_t n){
    if(n<91 || it->bInterfaceNumber!=0)return 0;
    if(!usbd_edpt_iso_alloc(p,129,34))return 0;
    if(!usbd_edpt_iso_activate(p,(const tusb_desc_endpoint_t *)(config+92)))return 0;
    return 91;
}
static bool send_audio(uint8_t p){
    if(!alt || pending)return true;
    pending=usbd_edpt_xfer(p,129,(uint8_t*)packet,fill_packet(packet));
    return pending;
}
static bool control(uint8_t p,uint8_t stage,const tusb_control_request_t *r){
    if(stage!=CONTROL_STAGE_SETUP)return true;
    static uint8_t zero;
    if(r->bmRequestType==0x81 && r->bRequest==10 && r->wIndex<=1)
        return tud_control_xfer(p,r,r->wIndex?&alt:&zero,1);
    if(r->bmRequestType==1 && r->bRequest==11 && r->wIndex==1 && r->wValue<=1){
        alt=r->wValue;
        if(!tud_control_status(p,r))return false;
        return send_audio(p);
    }
    return false;
}
static bool done(uint8_t p,uint8_t ep,xfer_result_t result,uint32_t bytes){
    (void)result;(void)bytes;
    if(ep!=129)return false;
    pending=false;
    return send_audio(p);
}
usbd_class_driver_t const *usbd_app_driver_get_cb(uint8_t *count){
    static const usbd_class_driver_t driver={
        .name="UAC1",.init=init,.reset=reset,.open=open_audio,
        .control_xfer_cb=control,.xfer_cb=done
    };
    *count=1;
    return &driver;
}
