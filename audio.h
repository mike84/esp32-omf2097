// The mixer alone owns libxmp state. The unpacked DOS data stays resident.
#include <atomic>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xmp.h"
#ifndef OMF_HOST
#include "rg_system.h"
#include "esp_rom_crc.h"
#endif
namespace omf {
struct Chunk {uint32_t offset,length;};
static uint8_t *base;
static const uint8_t *chunk(int i,int *len=nullptr){
    auto c=((const Chunk*)base)[i];
    if(len)*len=c.length;
    return base+c.offset;
}
static bool load(FILE *file){
    uint32_t hdr[3];
    if(!file||fread(hdr,1,12,file)!=12||memcmp(hdr,"OMF1",4)||hdr[1]!=3590850||hdr[2]!=0x3d3d2073)return false;
#ifdef OMF_HOST
    base=(uint8_t*)malloc(hdr[1]);
#else
    base=(uint8_t*)heap_caps_malloc(hdr[1],MALLOC_CAP_SPIRAM);
#endif
    if(!base||fread(base,1,hdr[1],file)!=hdr[1])return false;
#ifdef OMF_HOST
    uint32_t c=~0u;
    for(unsigned i=0;i<hdr[1];i++){c^=base[i];for(int k=0;k<8;k++)c=(c>>1)^((0-(c&1))&0xedb88320u);}
    return ~c==hdr[2];
#else
    return esp_rom_crc32_le(0,base,hdr[1])==hdr[2];
#endif
}
static std::atomic<int> song{5},effect{-1};
static xmp_context ctx;
static int playing=-1;
static bool change(int track){
    if(ctx){xmp_end_player(ctx);xmp_release_module(ctx);xmp_free_context(ctx);}
    playing=track;
    int n;
    auto data=chunk(10+track,&n);
    ctx=xmp_create_context();
    if(!ctx||xmp_load_module_from_memory(ctx,data,n)||xmp_start_player(ctx,22050,XMP_FORMAT_MONO)){
        if(ctx)xmp_free_context(ctx);
        ctx=nullptr;
        printf("OMF music load failed %d\n",track);return false;
    }
    xmp_set_player(ctx,XMP_PLAYER_INTERP,XMP_INTERP_LINEAR);
    xmp_set_player(ctx,XMP_PLAYER_DSP,0);
    return true;
}
static void mix(int16_t *out,int count){
    static const uint8_t *sample;
    static int n,pos,phase,rate;
    int track=song.load();
    if(track!=playing)change(track);
    if(!ctx||xmp_play_buffer(ctx,out,count*2,0))memset(out,0,count*2);
    int fx=effect.exchange(-1);
    if(fx>=0){
        sample=chunk(20+fx,&n);
        if(n>4)memcpy(&rate,sample,4);
        pos=4;phase=0;
    }
    for(int j=0;j<count;j++){
        int v=out[j];
        if(pos<n){
            v+=(int(sample[pos])-128)*112;
            phase+=rate;pos+=phase/22050;phase%=22050;
        }
        out[j]=v>32767?32767:v< -32768?-32768:v;
    }
}
#ifndef OMF_HOST
static void audio(void*){
    int16_t buf[256];
    rg_audio_frame_t frames[256];
    for(;;){
        mix(buf,256);
        for(int i=0;i<256;i++)frames[i]={buf[i],buf[i]};
        rg_audio_submit(frames,256);
    }
}
#endif
}
