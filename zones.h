// BK graphics are read once. The simulation advances only on fight ticks.
static uint8_t *zones;
static bool loadZones(FILE *f){return readBank(f,zones,196704,0xd67ad85d);}
struct Fragment {int16_t x,y,vx,vy;uint8_t life,kind;};
struct ArenaFx {
    Fragment bits[64];
    int head,ticks,mask,wall[2],shock[2],target;
    uint32_t seed;
    int roll(int n){seed=seed*1664525u+1013904223u;return (seed>>16)%n;}
    void burst(int x,int y,int dir,int power,bool guard){
        int count=guard?6:10+power/2;
        for(int i=0;i<count;i++){
            auto &b=bits[head++%64];
            b.x=x*16;b.y=y*16;
            b.vx=dir*(roll(164)-62);b.vy=roll(133)-100;
            b.life=7+roll(12);b.kind=guard?0:i%5==0?2:1;
        }
    }
    void drift(){
        for(auto &b:bits)if(b.life){
            b.life--;b.x+=b.vx;b.y+=b.vy;b.vy+=9;
            if(b.y>210*16){b.y=210*16;b.vy=-b.vy/2;b.vx=b.vx*3/4;}
        }
    }
    int phase()const{return ticks%165;}
    int lane()const{return (ticks/165*3+stage+4)%5;}
    int spikeX()const{static const int at[]={39,281,94,223,158};return at[lane()];}
    int orbX()const{return target+((phase()-98)*((ticks/165)%2?1:-1));}
    int orbY()const{return 112+(phase()-64)*2;}
    int strafeX()const{return target+(phase()-90)*3;}
};
static ArenaFx fx;
static void environmentHit(Bot &b,int amount,int high,int dir){
    if(!b.hp)return;
    int side=&b==&cpu;
    if(fx.mask&(1<<side))return;
    fx.mask|=1<<side;
    hit(b,dir,5,amount,high);
    if(arena==2&&!blocked)fx.shock[side]=14;
}
static void zoneStep(){
    fx.ticks++;
    for(int i=0;i<2;i++){
        if(fx.wall[i])fx.wall[i]--;
        if(fx.shock[i])fx.shock[i]--;
    }
    if(!zones||arena==0)return;
    int t=fx.phase();
    if(t==1)fx.mask=0;
    if(t==40)fx.target=limit((fx.ticks/165%2?cpu:player).x/256,65,255);
    for(auto b:{&player,&cpu}){
        if(b->safe||b->fallen)continue;
        int x=b->x/256,y=208+b->y/256;
        int side=x>160,away=side?-1:1;
        if((arena==2||arena==4)&&(x<=24||x>=296)&&b->move==HURT&&b->tick==0&&!fx.wall[side]){
            fx.wall[side]=26;
            fx.burst(side?295:25,y-45,away,20,arena==2);
            if(arena==2){
                fx.shock[b==&cpu]=14;b->hp=limit(b->hp-healthLoss(8),0,b->maxHP);b->stun+=4;
            }
            b->x+=away*15*256;
        }
        if(arena==1&&t>=80&&t<94&&abs(x-fx.spikeX())<24&&y>=153)
            environmentHit(*b,15,151-y,away);
        if(arena==2&&t>=76&&t<92&&((fx.ticks/165%2)?x>268:x<52))
            environmentHit(*b,12,-40,away);
        if(arena==3&&t>=64&&t<114&&abs(x-fx.orbX())<27&&
           fx.orbY()>=y-(b->move==DUCK||b->move==LOWBLOCK?55:82)&&fx.orbY()<=y+5)
            environmentHit(*b,16,fx.orbY()-y,away);
        if(arena==4&&t>=76&&t<=106&&abs(x-fx.strafeX())<19&&y>183)
            environmentHit(*b,8,-13,away);
    }
}
