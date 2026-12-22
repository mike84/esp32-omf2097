enum {EXT=29};
enum TechniqueType {NORMAL_TECH,RUSH_TECH,DOUBLE_TECH,GRAB_TECH,SNARE_TECH,ICE_TECH,SHOT_TECH,
    DIVE_TECH,SPIN_TECH,BOLT_TECH,RISE_TECH,KICK_TECH,BOUNCE_TECH,WARP_TECH,ARC_TECH};
struct Technique {
    const char *code;
    int key;
    bool air;
    TechniqueType style;
    int speed,power,link,points;
    bool ranged()const{return link&&style!=GRAB_TECH;}
};
#include "attacks.h"
static int commandPage;
struct Motion {
    int last,elapsed,buttons,pending,ttl;
    uint32_t history;
    bool matches(const char *s)const{
        uint32_t code=0,mask=0;
        while(*s){code=code*16+*s++-'0';mask=mask*16+15;}
        auto seq=history;
        if((seq&15)==5&&(code&15)!=5&&mask>15)seq>>=4;
        if((seq&mask)==code)return true;
        if(mask==15&&last==int(code))return true;
        if(code==0x36||code==0x236)return (seq&255)==0x26||(seq&4095)==0x256;
        if(code==0x14||code==0x214)return (seq&255)==0x24||(seq&4095)==0x254;
        if(code==0x5656)return (seq&4095)==0x656;
        if(code==0x1236)return (seq&4095)==0x426;
        if(code==0x3214)return (seq&4095)==0x624;
        return false;
    }
    int read(int keys,int dir,int id,bool air=false){
        int d=(keys&U?8:keys&D?2:5)+(!!(keys&R)-!!(keys&L))*dir;
        if(++elapsed>10){history=last==5?5:0;elapsed=11;}
        if(d!=last){history=(history<<4)|d;last=d;elapsed=0;}
        int pressed=keys&~buttons;buttons=keys;
        if(ttl>0&&!--ttl)pending=0;
        if(!(pressed&(P|K)))return pending;
        int longest=0,found=0;
        if(!air)for(int i=0;i<2;i++){
            auto &s=specials[id][i];
            if((pressed&s.key)&&matches(s.command)){
                longest=strlen(s.command);found=SPECIAL+i;
            }
        }
        for(int i=0;i<8;i++){
            auto &s=techniques[id][i];if(!s.code)break;
            if(s.air!=air||!(pressed&s.key)||!matches(s.code))continue;
            int len=strlen(s.code);
            if(len>longest){found=EXT+i;longest=len;}
        }
        if(found){pending=found;ttl=6;history=0;}
        return pending;
    }
};
