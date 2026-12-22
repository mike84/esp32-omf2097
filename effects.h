struct Tile {uint32_t offset,size;int16_t x,y;};
static void tile(int id,int frame,int dx=0,int dy=0){
    int slot=(id>=24?0:arena)*28+id;
    auto pic=((const Tile*)(zones+((const uint32_t*)zones)[slot]))[frame];
    auto p=zones+pic.offset;
    auto pal=(const uint16_t*)chunk(arena);
    for(auto end=p+pic.size;p<end;){
        int x=pic.x+dx+p[0]+256*p[1],y=20+pic.y+dy+p[2],n=p[3]+256*p[4];p+=5;
        if(y>=20&&y<220)for(int i=0;i<n;i++)if(unsigned(x+i)<320){
            auto &dst=screen[y*320+x+i];
            // Spike BK strips use index 135 for the projected floor shadow.
            if(arena==1&&id>=1&&id<=5&&p[i]==135)dst=(dst>>1)&0x7bef;
            else dst=pal[p[i]];
        }
        p+=n;
    }
}
static void warning(int x,int t){
    int col=t%10<5?gold:orange;
    for(int i=-1;i<=1;i+=2)for(int j=0;j<3;j++)
        box(x+i*(22-j*4)-2,202+j*3,5,2,col);
    box(x-16,214,33,2,col);
}
static void backdrop(){
    if(!zones)return;
    int t=fx.phase(),a=state==FIGHT?fx.ticks:age;
    if(arena<3)tile(0,(a/(arena?2:1))%2);
    if(arena==0){
        int lamp=(a/4)%22;
        if(lamp<3){
            int x=(a/88)%2?24:295;
            box(x-3,33,7,1,white);box(x,30,1,7,white);
        }
    }
    if(arena==2){
        if(a%45<9)tile(1+(a/45*3)%5,(a%45)/3);
        if(a%79<3)tile(12,0);
    }
    if(arena==3)for(int i=1;i<=4;i++)tile(i,(a/(4+i)+i)%4);
    if(state!=FIGHT)return;
    if(arena==1){
        if(t>=40&&t<134){
            int frame=t<80?(79-t)/10+1:limit((t-84)/10,0,4);
            tile(1+fx.lane(),frame);
        }
        if(t>=40&&t<80)warning(fx.spikeX(),t);
    }
    if(arena==2||arena==4)for(int i=0;i<2;i++){
        int timer=fx.wall[i];
        if(arena==2&&i==fx.ticks/165%2){
            if(t>=43&&t<76)warning(i?294:26,t);
            if(t>=76&&t<92)timer=t-75;
        }
        if(timer)tile(20+i,arena==2?(timer/2)%3:limit((26-timer)/2,0,4));
    }
    if(arena==3&&t>=40&&t<114){
        if(t<76)warning(fx.target,t);
        if(t<64)tile(15,0,fx.orbX()-23,fx.orbY()-36);
    }
    if(arena==4&&t>=40&&t<124){
        int frame=t<76?(t-40)/6:limit(6+(t-76)/5,6,14);
        tile(12,frame,fx.strafeX(),40+(t-40)/2);
        if(t<76)warning(fx.target,t);
        if(t>=76&&t<=106)for(int j=0;j<4;j++){
            int x=fx.strafeX()-j*3;
            box(x,95+((t*13+j*31)%100),1,7,gold);
            tile(13,j,x,186);
        }
    }
}
static void foreground(){
    if(!zones)return;
    if(state==FIGHT||(state==RESULT&&slow)){

        if(arena==2)for(int i=0;i<2;i++)if(fx.shock[i]){
            auto &b=i?cpu:player;tile(22,fx.shock[i]%6,b.x/256,188+b.y/256);
        }
        if(arena==3&&fx.phase()>=64&&fx.phase()<114)
            tile(17,0,fx.orbX(),fx.orbY()-20);
        if(spark)tile(blocked?26:24,blocked?(5-spark)*3/4:5-spark,sx,sy-20);
    }
    for(auto &b:fx.bits)if(b.life){
        int x=b.x/16,y=b.y/16;
        if(y<25||y>214)continue;
        if(b.kind==2){
            box(x-2,y-1,5,3,0x52ab);
            box(x-1,y-1,3,1,white);box(x+(b.life%3)-1,y,2,1,orange);
            continue;
        }
        int col=b.kind?(b.life>7?gold:orange):ice;
        int dx=limit(b.vx/10,-8,8),dy=limit(b.vy/10,-8,8);
        for(int j=1;j<=8;j++)box(x-dx*j/8,y-dy*j/8,1,1,col);
        box(x,y,2,2,b.life>6?white:col);
    }
}
