static const char *arenas[]={"STADIUM","DANGER ROOM","POWER PLANT","FIRE PIT","DESERT"};
static const char *story[]={
    "TEN WINS FOR THE GANYMEDE CONTRACT",
    "THE SCOUTS HAVE LEARNED YOUR NAME",
    "YOUR RIVAL HAS STUDIED YOUR TAPES",
    "THE CROWD IS BETTING AGAINST YOU",
    "ONE WIN FROM THE TOP HALF",
    "THE CHAMPION IS WATCHING TONIGHT",
    "THE LAST WILDCARD STANDS IN YOUR WAY",
    "THE SEMIFINAL IS ONE WIN AWAY",
    "WIN THIS AND FACE THE CHAMPION",
    "ONE LAST FIGHT FOR THE CONTRACT"
};
static void portrait(int id,int side,int bottom,bool pilot,int cell=-1){
    bool guest=pilot&&id>=11;
    const Pic &pic=guest?photo(id):((const Pic*)(portraits+512))[id+(pilot?11:0)];
    auto p=(guest?tour:portraits)+pic.offset;
    auto colors=(const uint16_t*)portraits;
    auto tint=paint(pilot?id:(side?cpu.pilot:player.pilot));
    int left=cell>=0?0:pilot?4:(152-pic.w)/2;
    if(cell>=0)bottom=pic.h;
    int span=pic.w>pic.h?pic.w:pic.h;
    for(auto end=p+pic.size;p<end;){
        int x=left+p[0],y=bottom-pic.h+p[1],n=p[2];p+=3;
        for(int i=0;i<n;i++,x++){
            int c=*p++;
            if(cell>=0){
                int col=cell%5*62+36+(x-pic.w/2)*50/span;
                int row=cell/5*57+53+(y-pic.h/2)*50/span;
                if(unsigned(col)<320&&unsigned(row)<240)
                    screen[row*320+col]=c<48?tint[c]:colors[c];
            }else if(unsigned(x)<160&&unsigned(y)<240)
                screen[y*320+(side?319-x:x)]=c<48?tint[c]:colors[c];
        }
    }
}
static void pilotScreen(){
    box(0,0,320,240,navy);
    label(160,6,"SELECT PILOT",white,2);
    for(int i=0;i<10;i++){
        int x=7+i%5*62,y=26+i/5*57;
        box(x,y,58,54,i==chosen?gold:0x220b);
        box(x+2,y+2,54,50,i==chosen?0x124d:0x08c6);
        if(portraits)portrait(i,0,0,true,i);
        else number(x+29,y+24,i+1,white);
    }
    auto &p=pilots[chosen];
    label(160,144,p.name,gold,2);
    int values[]={p.power,p.agility,p.endurance};
    const char *stat[]={"POWER","AGILITY","ENDURANCE"};
    int color[]={orange,ice,0x97ec};
    for(int i=0;i<3;i++){
        int y=166+i*17;
        label(52,y,stat[i]);number(294,y,values[i],color[i]);
        for(int k=0;k<20;k++)box(100+9*k,y,7,7,k<values[i]?color[i]:0x29c9);
    }
    box(0,219,320,1,ice);
    label(160,227,"A/START CHOOSE   RESET BUTTON CHECK",ice);
}
#include "newsroom.h"
static void ladder(){
    bool champ=state==END;
    memset(screen,0,320*240*2);
    if(portraits){
        portrait(player.id,0,168,false);
        if(!champ)portrait(cpu.id,1,168,false);
        portrait(player.pilot,0,168,true);
        if(!champ)portrait(cpu.pilot,1,168,true);
    }else{drawBot(player,0,(const uint16_t*)chunk(arena));drawBot(cpu,1,(const uint16_t*)chunk(arena));}
    box(0,0,320,20,navy);
    label(55,6,levels[difficulty],ice);
    label(160,6,champ?"TITLE WON":stage==9?"TITLE FIGHT":arenas[arena],gold);
    number(261,6,champ?10:stage+1,white);label(283,6,"/10");
    for(int i=0;i<10;i++)box(11+i*30,21,27,3,i<stage?ice:i==stage?gold:0x4208);
    if(champ){
        box(148,54,172,88,navy);label(234,66,"CHAMPION",gold,2);
        label(234,96,"WINS  10");label(223,114,"LOSSES");number(265,114,losses,orange);
    }else{
        box(138,78,44,32,navy);label(160,87,"VS",gold,2);
    }
    box(0,168,320,72,navy);
    for(int i=0;i<(champ?1:2);i++){
        int id=i?cpu.id:player.id;
        label(champ?160:i?240:80,173,names[id],i?orange:ice);
        label(champ?160:i?240:80,185,(i?cpu:player).driver().name);
    }
    if(!champ&&cpu.pilot>=11){
        auto &pic=photo(cpu.pilot);
        box(160,168,160,2,orange);
        caption((const char*)tour+pic.offset+pic.size,198,orange);
        return;
    }
    if(news&&!champ){
        bool reply=age>=105;
        int index=reply?121+cpu.pilot*11+player.pilot:player.pilot*11+cpu.pilot;
        box(reply?160:0,168,160,2,reply?orange:ice);
        caption(entry(index),198,reply?orange:ice);
        return;
    }
    if(champ){char points[32];snprintf(points,sizeof points,"FINAL SCORE %d",score.total);label(160,203,points,gold);}
    else label(160,203,story[stage],gold);
    label(160,224,champ?ladders[route].name:"START TO FIGHT",white);
}
