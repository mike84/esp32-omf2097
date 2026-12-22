#include "font.h"
namespace omf {
static uint16_t *screen;
static constexpr int ice=0x473f,orange=0xfba6,white=65535,navy=0x0884,gold=0xff07;
static void box(int x,int y,int w,int h,int col){
    int right=limit(x+w,0,320),bottom=limit(y+h,0,240);
    for(int j=limit(y,0,240);j<bottom;j++)
        for(int i=limit(x,0,320);i<right;i++)screen[j*320+i]=col;
}
static void label(int cx,int y,const char *s,int color=white,int scale=1){
    int x=cx-4*scale*strlen(s);
    for(;*s;s++,x+=8*scale)
        for(int j=0;j<8;j++)for(int i=0;i<8;i++)
            if(glyph[*s-32][j]&(128>>i))box(x+i*scale,y+j*scale,scale,scale,color);
}
static void number(int x,int y,int v,int color){
    char s[12];snprintf(s,sizeof s,"%02d",v);label(x,y,s,color);
}
static void shadow(const Bot &b){
    int x=b.x/256;
    int width=limit(32+b.y/1536,14,32);
    if(b.move==KO)width=50;
    for(int j=-4;j<=4;j++){
        int w=width*(20-j*j)/20;
        for(int i=limit(x-w,0,320);i<limit(x+w,0,320);i++){
            auto &pixel=screen[(207+j)*320+i];
            auto half=(pixel>>1)&0x7bef;
            pixel=(abs(j)>2||b.y< -8192)?half+((pixel>>2)&0x39e7):half;
        }
    }
}
static void drawBot(const Bot &b,int side,const uint16_t *pal){
    if(grabTime&&b.move>=EXT&&b.move<EXT+8&&b.tech().style==GRAB_TECH&&b.tech().code){
        Bot anim=b;anim.move=b.tech().link;drawBot(anim,side,pal);return;
    }
    auto &f=b.pose();
    auto p=b.bank()+f.offset;
    auto tint=paint(b.pilot);
    int x=b.x/256,y=208+b.y/256;
    if(b.move>=SPECIAL+2&&b.move<THROW&&b.id==1)x+=b.dir*(b.move==SPECIAL+2?100:95);
    for(auto end=p+f.size;p<end;){
        int col=x+b.dir*(f.x+p[0])-(b.dir<0),row=y+f.y+p[1],n=p[2];p+=3;
        if(side&&state==DESTROYING&&age>=54){
            // Keep each 8x8 patch together as it flies off the wreck.
            int t=age-54;
            for(int i=0;i<n;i++,col+=b.dir){
                int seed=((col+512)/8*73+(row+512)/8*109);
                int px=col+t*(seed%13-6),py=row-t*(seed%10+3)+t*t/3;
                if(unsigned(px)<320&&py>=20&&py<220)
                    screen[py*320+px]=t<2?gold:p[i]<48?tint[p[i]]:pal[p[i]];
            }
        }else if(row>=20&&row<220)for(int i=0;i<n;i++,col+=b.dir){
            int c=p[i];
            if(unsigned(col)<320)screen[row*320+col]=c<48?tint[c]:pal[c];
        }
        p+=n;
    }
}
static void drawShot(const Bot &b,int side,const uint16_t *pal){
    if(!b.shot.move)return;
    Bot fx=b;fx.move=b.shot.move>=EXT?techniques[b.id][b.shot.move-EXT].link:b.shot.move+2;fx.tick=b.shot.age;
    fx.x=b.shot.x*256;fx.y=-b.shot.y*256;fx.dir=b.shot.dir;
    drawBot(fx,side,pal);
}
static void banner(const char *s,int color){
    box(0,65,320,32,navy);box(0,65,320,2,color);box(0,95,320,2,color);
    label(160,75,s,color,2);
}
#include "versus.h"
#include "effects.h"
static void render(){
    if(state==CONTROLS){
        box(0,0,320,240,navy);
        label(160,15,"BUTTON CHECK",ice,2);
        label(160,42,"HOLD EACH BUTTON TO LIGHT IT UP");
        auto key=[](int x,int y,int mask,const char *s){
            bool down=oldKeys&mask;
            box(x-33,y-14,66,36,down?gold:0x29c9);
            label(x,y,s,down?navy:white);
        };
        key(181,161,P,"A PUNCH");key(265,102,K,"B KICK");
        key(69,89,U,"UP");key(69,175,D,"DOWN");
        key(35,132,L,"LEFT");key(103,132,R,"RIGHT");
        label(160,214,"START OR RESET TO RETURN",ice);
        return;
    }
    if(state==NEWS){newsroom();return;}
    if(state==PILOT){pilotScreen();return;}
    auto pal=(const uint16_t*)chunk(arena);
    auto bg=chunk(arena)+512;
    for(int i=0;i<64000;i++)screen[6400+i]=pal[bg[i]];
    box(0,0,320,20,navy);box(0,220,320,20,navy);
    if(state==VERSUS||state==END){ladder();return;}
    backdrop();
    if(state==SELECT){
        box(0,0,320,40,navy);box(0,38,320,2,ice);
        label(160,6,player.driver().name,gold,2);
        label(160,26,"RESET TO CHANGE PILOT",ice);
        box(10,53,119,156,navy);box(10,53,3,156,ice);
        label(70,62,"UP/DN TYPE",ice);
        for(int i=0;i<11;i++){
            int y=80+11*i;
            if(i==player.id)box(13,y-2,116,11,0x1250);
            label(71,y,names[i],i==player.id?gold:white);
        }
        shadow(player);drawBot(player,0,pal);
        box(140,57,168,25,navy);label(224,63,names[player.id],gold,2);
        label(57,227,"L/R LADDER",ice);
        box(140,82,168,15,navy);label(224,85,ladders[route].name,ice);
        label(146,227,"B",gold);label(183,227,levels[difficulty],white);
        label(270,227,"START GO",ice);
        return;
    }
    shadow(player);if(state!=DESTROYING||age<54)shadow(cpu);
    if(state!=DESTROYING||age<77)drawBot(cpu,1,pal);
    drawBot(player,0,pal);
    if(state==FIGHT){drawShot(player,0,pal);drawShot(cpu,1,pal);}
    for(int side=0;side<2;side++){
        Bot &b=side?cpu:player;
        int x=side?182:6,color=side?orange:ice;
        label(x+66,2,b.driver().name,color);
        for(int i=0;i<2;i++)box(x+(side?0:114)+10*i,2,7,7,i<rounds[side]?gold:0x4208);
        box(x,12,132,6,0x4208);
        int w=b.hp*132/b.maxHP;
        box(x+(side?132-w:0),12,w,5,w<=30?0xf920:color);
        int energy=132-b.stress*132/b.capacity;
        box(x,18,132,2,0x4208);box(x+(side?132-energy:0),18,energy,2,gold);
        if(b.dizzy&&state==FIGHT)label(x+66,25,"STUN",gold);
    }
    number(160,6,(clockTicks+29)/30,gold);
    label(42,227,"MATCH",ice);number(76,227,stage+1,white);
    label(165,227,grabTime?"THROW":player.move>=SPECIAL&&player.move<THROW?"SPECIAL":"A PUNCH   B KICK",player.move>=SPECIAL?gold:white);
    label(278,227,levels[difficulty],orange);
    foreground();
    if(state==FIGHT||state==RESULT){
        box(0,220,320,20,navy);
        char info[48];
        snprintf(info,sizeof info,"SCORE %d",score.total);label(76,227,info,gold);
        if(state==RESULT&&score.perfect)label(234,227,"PERFECT ROUND",gold);
        else if(state==RESULT&&score.vitality){
            snprintf(info,sizeof info,"VITALITY +%d",score.vitality);label(234,227,info,ice);
        }else if(score.hits>1){
            snprintf(info,sizeof info,"%d HIT COMBO",score.hits);label(234,227,info,ice);
        }else label(235,227,grabTime?"THROW":player.move>=SPECIAL&&player.move<THROW?"SPECIAL":levels[difficulty],ice);
        if(state==RESULT&&(rounds[0]==2||rounds[1]==2)){
            if(slow>0)capture(0);
            else if(age>=5)capture(1);
        }
    }
    if(state==INTRO){
        char title[]="ROUND 1";
        title[6]+=rounds[0]+rounds[1];
        banner(age<30?title:"FIGHT",gold);
        box(0,220,320,20,navy);label(160,227,"START FOR PAUSE AND MOVES",ice);
    }
    if(state==RESULT){
        bool over=rounds[0]==2||rounds[1]==2;
        if(slow){label(160,38,"K.O.",gold,2);}
        else{
            banner(drawRound?"DRAW":over?(won?"YOU WIN":"YOU LOSE"):(won?"ROUND WON":"ROUND LOST"),won?ice:orange);
            box(20,101,280,16,navy);
            label(160,106,canFinish?"A SCRAP    START SKIP":!over?"NEXT ROUND":won?(stage==9?"TITLE WON":"NEXT OPPONENT"):"RETRY SAME RIVAL",white);
        }
    }
    if(state==SCRAPPING||state==DESTROYING){
        box(0,26,320,26,navy);label(160,32,state==SCRAPPING?"SCRAP":"DESTRUCTION",gold,2);
        box(0,220,320,20,navy);
        label(160,227,state==DESTROYING?"TOTAL DESTRUCTION":chain?"DESTRUCTION READY":"B FOR DESTRUCTION",ice);
    }

    if(paused){
        box(7,22,306,196,navy);box(7,22,306,2,ice);
        label(160,30,names[player.id],white,2);
        if(!commandPage){
            label(160,55,"SPECIAL MOVES",ice);
            for(int i=0;i<2;i++)label(160,73+i*15,specials[player.id][i].guide,gold);
            label(160,110,"FORWARD IS TOWARD YOUR RIVAL",ice);
            label(160,126,"CLOSE FORWARD A TO THROW");
            label(160,142,"DOWN BACK B TO SWEEP");
            label(160,158,"CHAIN HITS WITH FRESH TAPS");
        }else{
            label(160,52,"F FORWARD   B BACK   D DOWN",ice);
            static const char *dirs[]={"","DB","D","DF","B","N","F"};
            for(int i=0;i<8;i++){
                auto &s=techniques[player.id][i];if(!s.code)break;
                char line[48];strcpy(line,s.air?"AIR  ":"");
                for(const char *c=s.code;*c;c++){strcat(line,dirs[*c-'0']);strcat(line," ");}
                strcat(line,s.key==P?"+ PUNCH":"+ KICK");label(160,66+i*13,line,gold);
            }
            label(160,172,"N RELEASE   DF DOWN FORWARD",ice);
        }
        label(160,188,commandPage?"L/R  MAIN MOVES":"L/R  MORE MOVES",gold);
        label(160,204,"START RESUME   RESET SELECT",white);
    }
}
}
