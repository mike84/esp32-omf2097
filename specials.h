// Directions use the AF keypad convention, relative to the opponent.
// Input strings run oldest to newest. Allow the diagonal to be skipped.
enum {SPECIAL=21};
enum Style {RUSH,RISE,SHOT,DIVE};
struct Signature {
    const char *command,*guide;
    int key,style,speed,damage,height;
};
static const Signature specials[11][2]={
    {{"36","DOWN FORWARD A",P,RUSH,7,30,50},{"14","DOWN BACK A",P,SHOT,10,26,59}},
    {{"14","DOWN BACK B",K,SHOT,10,30,0},{"14","DOWN BACK A",P,SHOT,11,26,79}},
    {{"36","DOWN FORWARD B",K,RISE,5,30,42},{"656","FORWARD TWICE A",P,RUSH,6,26,41}},
    {{"525","TAP DOWN RELEASE A",P,RISE,3,30,55},{"656","FORWARD TWICE A",P,RUSH,7,30,50}},
    {{"14","DOWN BACK A",P,SHOT,8,30,48},{"656","FORWARD TWICE A",P,RUSH,8,30,50}},
    {{"36","DOWN FORWARD A",P,RISE,4,26,46},{"36","DOWN FORWARD B",K,DIVE,9,26,45}},
    {{"36","DOWN FORWARD A",P,RUSH,8,30,45},{"214","DOWN BACK A",P,SHOT,10,20,60}},
    {{"454","BACK TWICE A",P,RUSH,6,30,45},{"525","TAP DOWN RELEASE B",K,RISE,2,30,50}},
    {{"656","FORWARD TWICE A",P,RUSH,9,30,50},{"36","DOWN FORWARD A",P,RISE,5,34,48}},
    {{"14","DOWN BACK A",P,SHOT,7,24,60},{"14","DOWN BACK B",K,DIVE,9,28,45}},
    {{"252","DOWN TWICE A",P,RUSH,2,33,16},{"236","DOWN FORWARD A",P,SHOT,9,30,57}}
};
static uint8_t *extra;
static uint8_t *portraits;
static bool readBank(FILE *f,uint8_t *&extra,int size,uint32_t crc){
    if(!f)return false;
#ifdef OMF_HOST
    extra=(uint8_t*)malloc(size);
#else
    extra=(uint8_t*)heap_caps_malloc(size,MALLOC_CAP_SPIRAM);
#endif
    bool ok=extra&&fread(extra,1,size,f)==size;
    fclose(f);
    if(ok){
#ifdef OMF_HOST
        uint32_t c=~0u;
        for(int i=0;i<size;i++){c^=extra[i];for(int k=0;k<8;k++)c=(c>>1)^((0-(c&1))&0xedb88320u);}
        ok=~c==crc;
#else
        ok=esp_rom_crc32_le(0,extra,size)==crc;
#endif
    }
    if(!ok){free(extra);extra=nullptr;}
    return ok;
}
static bool loadVS(FILE *f){return readBank(f,portraits,127149,0xb1ff77f6);}
#include "commands.h"
static const char *levels[]={"EASY","NORMAL","HARD"};
static int difficulty=1;
struct Projectile {int x,y,dir,age,move;};
