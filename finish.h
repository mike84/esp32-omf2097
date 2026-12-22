// A close forward punch grabs unless a special motion takes precedence.
static bool beginThrow(Bot &a,Bot &b,int keys,int tap){
    if(!finishBank||!(tap&P)||(keys&(U|D|K))||a.y||b.y||a.stun||b.stun||
       a.dizzy||a.fallen||a.safe||b.fallen||b.safe||a.move>=JAB||b.move>=JAB||abs(a.x-b.x)>47*256)return false;
    int dir=a.x<b.x?1:-1;
    if(!(keys&(dir>0?R:L)))return false;
    Motion trial=a.motion;
    if(extra){
        int choice=trial.read(keys,dir,a.id);
        if(choice&&(choice<EXT||techniques[a.id][choice-EXT].style!=NORMAL_TECH))return false;
    }
    grabCPU=&a==&cpu;grabDir=dir;grabTime=1;grabStart=b.x;
    // Toss over the shoulder, or out of the corner if the wall is behind us.
    grabEnd=limit(a.x+(dir*(a.x/256-160)<-90?dir:-dir)*86*256,24*256,296*256);
    a.dir=dir;b.dir=-dir;a.set(THROW);b.set(HURT);
    a.motion=b.motion={};a.buffer=b.buffer=0;effect=4;
    return true;
}
static bool throwStep(){
    Bot &a=grabCPU?cpu:player,&b=grabCPU?player:cpu;
    int t=grabTime++;
    bool special=a.move>=EXT;
    if(special){
        auto &s=a.tech();
        int origin=a.move;
        a.move=s.link;
        a.tick=t*(a.action().duration-1)/24;
        a.move=origin;
        if(s.air)a.y=-(24-t)*3*256;
        int swing=t<=12?t:24-t;
        b.set(WRECK);b.tick=0;
        b.x=a.x+grabDir*(12-t)*4*256;
        b.y=a.y-swing*5*256;
        if(t<24)return false;
        a.y=0;
    }else a.tick=t*(a.action().duration-1)/24;
    if(t<5){b.tick=t;return false;}
    int u=t-5;
    b.set(WRECK);b.tick=0;
    b.x=grabStart+(grabEnd-grabStart)*u/19;
    b.y=-u*(19-u)*210;
    if(t<24)return false;
    b.dir=grabEnd>a.x?-1:1;
    score.contact(a,a.move);
    int damage=special?a.tech().power:a.action().damage;
    b.hp=limit(b.hp-healthLoss(a.driver().damage(damage)),0,b.maxHP);b.fatigue(damage);
    b.set(KO);b.fallen=13;b.y=0;
    a.set(IDLE);a.dir=-b.dir;grabTime=0;
    sx=b.x/256;sy=195;spark=5;blocked=false;freeze=3;
    emitHit(-b.dir,42);effect=1;
    return true;
}
static uint32_t finishHistory;
static bool originalCommand(int keys,int tap,int index){
    int d=(keys&U?8:keys&D?2:5)+player.dir*(!!(keys&R)-!!(keys&L));
    if((finishHistory&15)!=unsigned(d))finishHistory=(finishHistory<<4)|d;
    auto cmd=(const char*)player.endData()+10*index;
    uint32_t value=0,mask=0;
    for(;*cmd>='1'&&*cmd<='9';cmd++){value=value*16+*cmd-'0';mask=mask*16+15;}
    return (tap&(*cmd=='P'?P:K))&&(finishHistory&mask)==value;
}
static void beginFinish(bool destroy){
    state=destroy?DESTROYING:SCRAPPING;age=0;finishHistory=0;chain=false;
    player.x=(160-player.dir*38)*256;cpu.x=(160+player.dir*38)*256;
    cpu.dir=-player.dir;player.set(destroy?DESTROY:SCRAP);cpu.set(WRECK);
    cpu.tick=destroy?3:2;effect=5;
}
static void finishStep(int keys,int tap){
    bool destroy=state==DESTROYING;
    int len=destroy?78:88;
    if(tap&START){canFinish=false;chain=false;state=RESULT;age=105;cpu.y=0;cpu.set(KO);player.set(WIN);return;}
    if(!destroy&&((tap&K)||originalCommand(keys,tap,1)))chain=true;
    player.tick=limit(age*(player.action().duration-1)/(len-10),0,player.action().duration-1);
    int lift=limit(age-6,0,48);
    cpu.y=-lift*(48-lift)*(destroy?37:23);
    cpu.tick=age<12?1:age<46?2:3;
    if(age==12||age==30||age==46||(destroy&&age==54)){
        effect=age==30?0:1;
        fx.burst(cpu.x/256,185+cpu.y/256,player.dir,destroy?56:35,false);
    }
    if(age>=len){
        if(chain){beginFinish(true);return;}
        score.finish(destroy);
        player.set(WIN);cpu.set(KO);cpu.y=0;canFinish=false;state=RESULT;age=96;
    }
}
