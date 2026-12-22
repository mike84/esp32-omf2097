// Native cabinet arcade adaptation. See pack.py for AF/BK conversion.
#include "audio.h"
#include <initializer_list>
namespace omf {
enum Key {L=1,R=2,U=4,D=8,P=16,K=32,START=64,MENU=128};
enum Move {IDLE,WALK,DUCK,BLOCK,LOWBLOCK,HURT,JUMP,WIN,KO,JAB};
enum State {CONTROLS,PILOT,SELECT,VERSUS,NEWS,INTRO,FIGHT,RESULT,END,SCRAPPING,DESTROYING};
struct Action {uint32_t offset;uint16_t duration;uint8_t damage,level;};
struct Robot {int hp,speed,reverse,jump,gravity;Action moves[21];};
#pragma pack(push,1)
struct Frame {uint32_t offset;int16_t x,y;uint16_t size,until;int16_t reach,height;};
#pragma pack(pop)
static_assert(sizeof(Frame)==16 && sizeof(Robot)==188);
static const char *names[]={"JAGUAR","SHADOW","THORN","PYROS","ELECTRA","KATANA","SHREDDER","FLAIL","GARGOYLE","CHRONOS","NOVA"};
static int limit(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static uint32_t seed=0x398121;
static int randomInt(int n){
    seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
    return seed%n;
}
#include "specials.h"
enum {THROW=25,SCRAP,DESTROY,WRECK};
static uint8_t *finishBank;
static bool loadFinish(FILE *f){return readBank(f,finishBank,682504,0x3433c36c);}
static int healthLoss(int power){return (power+1)/2;}
#include "pilots.h"
struct Bot {
    int pilot,maxHP,stress,capacity,dizzy;
    const Pilot &driver()const{return pilot<11?pilots[pilot]:roster[pilot-11].driver;}
    void fatigue(int damage){
        if(dizzy){dizzy=0;stress=0;}
        stress+=(damage*2+12)*256;
        if(stress>=capacity){stress=capacity;dizzy=32;}
    }
    int fallen,safe,links,press,connect,airHits;
    const Technique &tech()const{return techniques[id][move-EXT];}
    int duration()const{return move>=EXT?limit(action().duration,11,36):action().duration;}
    const uint8_t *endData()const{return finishBank+((const uint32_t*)finishBank)[id];}
    Motion motion;
    Projectile shot;
    const Signature &signature()const{return specials[id][move-SPECIAL];}
    const uint8_t *bank()const{
        if(move>=THROW&&move<EXT)return endData();
        return move<SPECIAL?(const uint8_t*)model:extra+((const uint32_t*)extra)[id];
    }
    int id,x,y,vx,vy,dir,hp,move,tick,stun,buffer,button;
    bool landed;
    const Robot *model;
    const Action &action()const{return move<SPECIAL?model->moves[move]:((const Action*)(bank()+20))[move>=EXT?move-EXT+4:move-(move>=THROW?int(THROW):int(SPECIAL))];}
    const Frame &pose()const{
        auto &a=action();
        auto f=(const Frame*)(bank()+a.offset);
        int t=move>=EXT&&move<EXT+8&&tech().code?limit(tick,0,a.duration-1):tick%a.duration;
        while(t>=f->until)++f;
        return *f;
    }
    void init(int type,int px,int face,int pilotId=0){
        *this={};id=type;x=px*256;dir=face;
        model=(const Robot*)chunk(100+id);pilot=pilotId;hp=maxHP=driver().health(model->hp);
        // Shadow has 45 endurance units, all other DOS HARs have 55.
        capacity=(id==1?45:55)*256*36*(driver().endurance+16)/23/10;
    }
    void set(int m){
        if(move!=m){move=m;tick=0;}
    }
    void update(int keys,int target,bool human=true){
        if(safe)safe--;
        if(!dizzy&&!stun&&stress>0)
            stress=limit(stress-192*(driver().endurance+30)/25,0,capacity);
        if(dizzy&&!stun&&!fallen&&!y){
            set(HURT);tick=(dizzy/4)%3;buffer=motion.pending=0;
            if(!--dizzy){stress=0;set(IDLE);}
            return;
        }
        if(fallen){
            fallen--;
            if(y||vy){
                x+=vx;y+=vy;vy+=320;
                if(y>=0){y=vy=vx=0;}
            }
            if(fallen==0){set(IDLE);safe=6;y=vx=vy=0;}
            else if(fallen<5)set(DUCK);
            else if(fallen<15){set(KO);tick=limit(15-fallen,0,4);}
            else{set(HURT);tick=limit(19-fallen,0,4);}
            return;
        }
        int tap=keys&~press;press=keys;
        if(human&&extra)motion.read(keys,dir,id,y<0);
        if(move>=EXT){
            auto &s=tech();
            if(s.ranged()&&tick==3&&!shot.move){
                int height=s.style==SNARE_TECH||(s.style==ICE_TECH&&id==1)?0:
                    s.style==ARC_TECH?68:48-y/256;
                shot={x/256+dir*28,height,dir,0,move};
            }else if(s.style==WARP_TECH&&tick==6){
                x=(keys&L)?24*256:(keys&R)?296*256:target+dir*46*256;
                dir=target>=x?1:-1;
            }else if(!s.ranged()&&tick>=1&&tick<duration()-3){
                x+=dir*s.speed*256;
            }
        }else if(move>=SPECIAL&&move<THROW){
            auto &s=signature();
            if(s.style==SHOT){
                if(tick==5&&!shot.move)shot={x/256+dir*30,s.height,dir,0,move};
            }else if(tick>=2&&tick<action().duration-3){
                x+=dir*s.speed*256;
            }
        }
        if(keys&(P|K)){buffer=4;button=keys&K?1:0;}
        else if(buffer)buffer--;
        if(y||vy){
            y+=vy;vy+=driver().speed(model->gravity);x+=vx;
            if(y>=0){y=vy=vx=airHits=0;if(move==19||move==20||(move>=EXT&&tech().air))set(IDLE);}
        }
        tick++;
        if(stun){if(--stun)return;set(IDLE);}
        if(move>=JAB){
            bool cancel=connect&&links<3&&((tap&(P|K))||motion.pending||(buffer==4&&!(keys&(P|K))));
            if(connect)connect--;
            if(tick<duration()&&!cancel)return;
            links=cancel?links+1:0;connect=0;set(IDLE);
        }
        dir=target>=x?1:-1;
        int walk=!!(keys&R)-!!(keys&L),rel=walk*dir;
        if(motion.pending>=EXT){
            const auto &s=techniques[id][motion.pending-EXT];
            if(s.air==bool(y)&&!(shot.move&&s.ranged())){
                set(motion.pending);motion.pending=buffer=0;landed=false;
                if(s.air)vx=0;
                if(s.air&&s.style==RUSH_TECH&&vy<512)vy=512;
                if(s.style==DIVE_TECH||s.style==BOUNCE_TECH)vy=7*256;
                if(s.style==RISE_TECH||s.style==KICK_TECH){
                    vy=driver().jump(model->jump)*3/5;y=-1;vx=0;
                }
                if(s.style==GRAB_TECH&&s.air)vy=4*256;
                effect=s.key==K?5:4;return;
            }
            motion.pending=0;
        }
        if(!y&&motion.pending&&!shot.move){
            set(motion.pending);motion.pending=buffer=0;landed=false;
            auto &s=signature();
            if(s.style==RISE||s.style==DIVE){
                vy=driver().jump(model->jump)*(s.style==RISE?3:2)/5;y=-1;vx=0;
            }
            effect=s.key==K?5:4;
            return;
        }
        if(!y&&(keys&U)){
            vy=driver().jump(model->jump);vx=walk*driver().speed(model->speed);y=-1;
        }
        if(buffer){
            connect=0;
            int pair=y?5:keys&D?(rel>0?3:rel<0?4:2):rel<0?1:0;
            set(JAB+pair*2+button);landed=false;buffer=0;
            if(rel>0&&!y&&!(keys&D))x+=dir*7*256;
            effect=4+button;
        }else if(y)set(JUMP);
        else if(keys&D)set(rel<0?LOWBLOCK:DUCK);
        else{
            set(rel<0?BLOCK:rel?WALK:IDLE);
            x+=walk*driver().speed(rel<0?model->reverse:model->speed);
        }
    }
};
static Bot player,cpu;
static int losses,arena,stage,age,clockTicks,oldKeys,think,aiKeys,spark,sx,sy,freeze;
static State state;
static bool paused,won,blocked;
static void resetZone();
static int rounds[2],slow;
static bool drawRound;
static int grabTime,grabDir,grabStart,grabEnd;
static bool grabCPU,canFinish,chain;

static void restart(bool newMatch=true);
#include "score.h"
static void restart(bool newMatch){
    if(newMatch)score.beginMatch();
    if(newMatch)rounds[0]=rounds[1]=0;
    slow=0;drawRound=false;
    resetZone();grabTime=0;canFinish=chain=false;
    int rival=10*route+stage;
    player.init(player.id,83,1,chosen);cpu.init(roster[rival].robot,237,-1,11+rival);
    age=think=freeze=spark=aiKeys=0;
    clockTicks=60*30;state=newMatch?VERSUS:INTRO;song=arena;effect=newMatch?20:9;
}
static void selectScreen(int id){
    score={};resetZone();stage=losses=0;paused=false;state=SELECT;age=0;song=5;spark=0;
    arena=ladders[route].zones[0];player.init(id,222,1,chosen);
}
static void emitHit(int dir,int power);
static void hit(Bot &b,int dir,int level,int damage,int high,const Bot *attacker=nullptr,int source=-1){
    if(b.fallen||b.safe)return;
    blocked=(b.move==BLOCK&&level!=4)||(b.move==LOWBLOCK&&level!=7);
    int dmg=limit(damage,6,50);
    b.x+=dir*(blocked?5:dmg<=14?5:8+dmg/5)*256;
    spark=5;sx=b.x/256-dir*15;sy=208+b.y/256+high;
    emitHit(dir,dmg);
    freeze=blocked?1:2;
    if(!blocked){
        if(attacker)score.contact(*attacker,source<0?attacker->move:source);
        int loss=healthLoss(attacker?attacker->driver().damage(dmg):dmg);
        b.hp=limit(b.hp-loss,0,b.maxHP);b.fatigue(dmg);b.set(HURT);b.tick=0;
        b.links=b.connect=0;b.stun=5+dmg/6;b.buffer=b.motion.pending=0;
    }else b.stun=4;
    effect=blocked?2:dmg>16?1:0;
}
#include "zones.h"
static void resetZone(){fx={};}
static void emitHit(int dir,int power){fx.burst(sx,sy,dir,power,blocked);}
static void advanceShot(Bot &a,Bot &b){
    auto &p=a.shot;
    if(!p.move||b.fallen||b.safe)return;
    if(p.move>=EXT){
        const auto &s=techniques[a.id][p.move-EXT];
        p.age++;p.x+=p.dir*s.speed;
        if(s.style==SNARE_TECH)p.x=a.x/256+30*p.dir;
        if(s.style==ARC_TECH)p.y+=6-p.age/2;
        if(s.air)p.y-=5;
        int high=-p.y-b.y/256;
        if(s.style==SNARE_TECH)high=-45-b.y/256;
        int range=s.style==SNARE_TECH?43:26;
        if(abs(p.x-b.x/256)<=range&&high>=-90&&high<=5){
            hit(b,p.dir,s.style==SNARE_TECH||p.y==0?4:5,s.power,high,&a,p.move);
            if(!blocked&&(s.style==ICE_TECH||s.style==SNARE_TECH))b.stun=28;
            p.move=0;
        }else if(p.x< -40||p.x>360||p.age>60||p.y< -18)p.move=0;
        return;
    }
    auto &s=specials[a.id][p.move-SPECIAL];
    p.x+=p.dir*s.speed;p.age++;
    int high=-p.y-b.y/256;
    if(a.id==1)high+=p.y?40:-25;
    if(abs(p.x-b.x/256)<23&&high<=4&&high>=((b.move==DUCK||b.move==LOWBLOCK)?-53:-91)){
        hit(b,p.dir,s.height?5:4,s.damage,high,&a,p.move+2);
        if(a.id==9&&!blocked)b.stun=23;
        p.move=0;
    }else if(p.x< -40||p.x>360)p.move=0;
}
static void strike(Bot &a,Bot &b){
    if(grabTime||a.move<JAB||b.fallen||b.safe)return;
    if(a.landed&&a.move>=EXT&&a.tech().style==DOUBLE_TECH&&a.tick==8)a.landed=false;
    if(a.landed)return;
    if(a.id==10&&a.move==SPECIAL&&a.tick==10&&!b.y){
        a.landed=true;hit(b,a.dir,4,33,-12,&a);return;
    }
    auto &f=a.pose();
    int gap=(b.x-a.x)/256*a.dir;
    bool low=b.move==DUCK||b.move==LOWBLOCK||(b.move>=13&&b.move<=18);
    bool special=a.move>=SPECIAL;
    int reach=f.reach,high=(a.y-b.y)/256+f.height;
    if(a.move>=EXT){
        auto &s=a.tech();
        if(s.ranged()||s.style==WARP_TECH)return;
        if(s.style==GRAB_TECH){
            if(a.tick<1||a.tick>=a.duration()-2||b.y||b.stun||grabTime)return;
            int span=abs(a.x-b.x)/256;
            if(s.air&&(a.y>-23*256||a.y< -114*256))return;
            if(span>(s.air?46:52))return;
            grabDir=b.x==a.x?a.dir:b.x>a.x?1:-1;
            grabCPU=&a==&cpu;grabTime=1;grabStart=b.x;grabEnd=limit(a.x-grabDir*92*256,24*256,296*256);
            if(abs(grabEnd-a.x)<42*256)grabEnd=a.x+grabDir*92*256;
            a.dir=grabDir;b.dir=-grabDir;a.landed=true;
            a.vx=a.vy=b.vx=b.vy=0;a.buffer=b.buffer=0;
            a.motion=b.motion={};b.set(HURT);effect=4;return;
        }
        if(a.tick<2||a.tick>=a.duration()-2)return;
        if(reach<=0){reach=s.style==NORMAL_TECH?45:59;high=(a.y-b.y)/256-44;}
        if(s.style==DIVE_TECH||s.style==BOUNCE_TECH){high=(a.y-b.y)/256-5;reach=40;}
    }else if(special){
        auto &sig=a.signature();
        if(sig.style==SHOT||a.tick<3||a.tick>=a.action().duration-3)return;
        if(reach<=0){reach=48;high=(a.y-b.y)/256-sig.height;}
    }
    if(reach<=0||gap<0||gap>reach+18||high>4||high<(low?-57:-91))return;
    a.landed=true;
    int damage=a.move>=EXT?a.tech().power:special?a.signature().damage:a.action().damage;
    hit(b,a.dir,a.action().level,damage,high,&a);
    if(!blocked){
        a.connect=6;
        if(a.move>=EXT&&a.tech().style==BOUNCE_TECH)a.vy=-9*256;
        if((a.move==17||a.move==11||b.y<0)&&b.airHits<3){
            b.y=limit(b.y,-96*256,-1);b.vy=-(9-b.airHits)*256;b.vx=a.dir*200;b.airHits++;
            b.stun=limit(b.stun+5,8,20);
        }
    }
    if(!blocked&&!b.y&&b.hp&&a.action().level==4&&(a.move==14||a.move==16||a.move==18)){
        b.fallen=19;b.stun=0;b.motion={};b.y=-1;
        b.vx=a.dir*280;b.vy=-(a.move==18?8:a.move==14?7:6)*256;
    }
}
#include "finish.h"
static int decide(){
    if(--think>0)return aiKeys;
    think=(difficulty==0?10:difficulty==1?4:2)+randomInt(6);
    int gap=abs(player.x-cpu.x)/256;
    int forward=player.x>cpu.x?R:L,back=forward^3;
    int roll=randomInt(100);
    if(difficulty==0&&roll<36)return aiKeys=0;
    if(difficulty==2&&extra&&!cpu.shot.move&&cpu.move<JAB&&!cpu.y&&!cpu.stun&&roll<25){
        cpu.motion.pending=SPECIAL+randomInt(2);
        int slot=randomInt(7);
        auto &s=techniques[cpu.id][slot];
        if(s.code&&!s.air)cpu.motion.pending=EXT+slot;
        return aiKeys=forward;
    }
    if(gap>83)return aiKeys=forward|(roll<13?U:0);
    if(player.move>=JAB&&roll<5+difficulty*20+stage*3)return aiKeys=back|(player.action().level==4?D:0);
    if(roll<15)return aiKeys=back;
    if(roll<28)return aiKeys=forward;
    if(roll<42-stage*2)return aiKeys=0;
    static const int mods[]={0,L,R,D,D|L,D|R,U};
    return aiKeys=mods[randomInt(7)]|(randomInt(2)?P:K);
}
static void step(int keys){
    int tap=keys&~oldKeys;oldKeys=keys;
    if(state==CONTROLS){if(tap&(MENU|START))state=PILOT;return;}
    if(state==PILOT){
        if(tap&MENU){state=CONTROLS;return;}
        if(tap&(L|R|U|D)){
            if(tap&(U|D))chosen=(chosen+5)%10;
            else chosen=chosen/5*5+(chosen%5+(tap&R?1:4))%5;
            effect=19;
        }
        if(tap&(START|P)){selectScreen(player.id);effect=20;}
        return;
    }
    if(state==SELECT){
        if(tap&MENU){state=PILOT;effect=19;return;}
        age++;player.tick++;
        if(tap&(U|D)){selectScreen((player.id+(tap&D?1:10))%11);effect=19;}
        if(tap&(L|R)){route=(route+(tap&R?1:3))%4;selectScreen(player.id);effect=19;}
        if(tap&K){difficulty=(difficulty+1)%3;effect=19;}
        if(tap&(START|P))restart();
        return;
    }
    if(tap&MENU){selectScreen(player.id);return;}
    if(state==NEWS){
        if(++age>=165||(age>6&&(tap&(START|P|K)))){
            if(tap&START||++score.page>=(won&&stage==9?3:2))advanceMatch();
            else age=0;
        }
        return;
    }
    if(state==VERSUS){
        if(++age>=210||(age>8&&(tap&(START|P|K)))){
            state=INTRO;age=0;effect=9;
        }
        return;
    }
    if((state==INTRO||state==FIGHT)&&(tap&START)){paused=!paused;commandPage=0;}
    if(paused){if(tap&(L|R|P|K))commandPage^=1;return;}
    if(state==RESULT&&slow){
        Bot &loser=won?cpu:player,&winner=won?player:cpu;
        int t=33-slow;
        if(!(t%3)){
            fx.drift();
            if(winner.tick+1<winner.action().duration)winner.tick++;
            if(t==9){loser.set(KO);loser.tick=0;}
            else if(loser.tick+1<loser.action().duration)loser.tick++;
        }
        loser.x=limit(loser.x+winner.dir*128,24*256,296*256);
        loser.y=-t*(33-t)*25;
        if(!--slow){loser.y=0;winner.set(WIN);winner.tick=0;}
        return;
    }
    fx.drift();
    age++;
    if(state==INTRO){
        player.tick++;cpu.tick++;
        if(age==30)effect=10;
        if(age>=43){state=FIGHT;age=0;}
        return;
    }
    if(state==END){if(tap&(P|K|START))selectScreen(player.id);return;}
    if(state==SCRAPPING||state==DESTROYING){finishStep(keys,tap);return;}
    if(state==RESULT){
        if(canFinish&&age<=100){
            if(tap&START){canFinish=false;age=105;}
            else if((tap&P)||originalCommand(keys,tap,0)){beginFinish(false);return;}
        }
        for(auto b:{&player,&cpu})if(b->tick+1<b->action().duration)b->tick++;
        if(rounds[0]<2&&rounds[1]<2){
            if(age>50||(age>18&&(tap&(START|P|K))))restart(false);
            return;
        }
        if(age>32&&((!canFinish&&(tap&(P|K|START)))||age>105)){
            if(news)score.newscast();else advanceMatch();
        }
        return;
    }
    if(spark)spark--;
    if(freeze){
        if(tap&(P|K)){
            player.motion.read(keys,player.dir,player.id,player.y<0);
            player.buffer=5;player.button=(tap&K)?1:0;
        }
        freeze--;return;
    }
    if(score.window&&!--score.window)score.cashCombo();
    if(grabTime){
        if(!throwStep())return;
    }else{
    int ai=decide();
    if(beginThrow(player,cpu,keys,tap)|| (difficulty==2&&beginThrow(cpu,player,ai,ai)))return;
    player.update(keys,cpu.x);cpu.update(ai,player.x,false);
    if(abs(player.y-cpu.y)<55*256&&abs(player.x-cpu.x)<36*256){
        int mid=limit((player.x+cpu.x)/2,42*256,278*256);
        int diff=player.x<cpu.x?18*256:-18*256;
        player.x=mid-diff;cpu.x=mid+diff;
    }
    advanceShot(player,cpu);advanceShot(cpu,player);
    if(age&1){strike(player,cpu);strike(cpu,player);}
    else{strike(cpu,player);strike(player,cpu);}
    zoneStep();
    for(auto b:{&player,&cpu})b->x=limit(b->x,24*256,296*256);
    }
    if(--clockTicks<=0||!player.hp||!cpu.hp){
        won=player.hp*cpu.maxHP>cpu.hp*player.maxHP;
        drawRound=player.hp*cpu.maxHP==cpu.hp*player.maxHP;
        score.endRound();
        if(!drawRound)rounds[won?0:1]++;
        if(rounds[1]==2)losses++;
        canFinish=finishBank&&rounds[0]==2&&!cpu.hp;
        finishHistory=0;
        state=RESULT;age=0;
        slow=!drawRound&&(!cpu.hp||!player.hp)?33:0;
        for(auto b:{&player,&cpu}){
            b->y=0;b->shot={};
            if(drawRound)b->set(IDLE);
            else if((b==&player)!=won){b->set(slow?HURT:KO);b->tick=0;}
            else if(!slow)b->set(WIN);
        }
    }
}
}

#include "screen.h"
#include "board.h"
