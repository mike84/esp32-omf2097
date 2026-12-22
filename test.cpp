#include "game.cpp"
#include <assert.h>
using namespace omf;
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    assert(load(fopen("One Must Fall 2097.img","rb")));

    assert(loadAttacks(fopen("omf-attack1.dat","rb")));
    assert(loadVS(fopen("omf-vs1.dat","rb")));
    assert(loadZones(fopen("omf-zones1.dat","rb")));
    assert(loadFinish(fopen("omf-finish1.dat","rb")));
    assert(loadNews(fopen("omf-news1.dat","rb")));
    assert(loadTour(fopen("omf-tour1.dat","rb")));
    static uint16_t pixels[320*240];screen=pixels;
    auto dump=[](const char *path){render();auto f=fopen(path,"wb");fwrite(screen,2,76800,f);fclose(f);};
    selectScreen(0);state=PILOT;dump("pilot.raw");
    step(R);step(0);step(D);step(0);assert(chosen==6);
    step(P);assert(state==SELECT&&player.pilot==6);
    step(MENU);assert(state==PILOT);
    step(0);step(MENU);assert(state==CONTROLS);step(P|R);dump("controls.raw");step(START);assert(state==PILOT);
    for(int r=0;r<4;r++)for(int p=0;p<10;p++)for(int i=0;i<11;i++){
        route=r;
        chosen=p;state=PILOT;render();step(0);step(START);
        selectScreen(i);restart();
        assert(player.pilot==p&&player.id==i&&player.hp==player.maxHP);
        assert(arena==ladders[r].zones[0]);

        int counts[5]={};
        for(int fight=0;fight<10;fight++){
            assert(stage==fight&&arena==ladders[r].zones[fight]&&arena<5);
            counts[arena]++;
            assert(cpu.pilot==11+r*10+fight&&cpu.id==roster[r*10+fight].robot);
            if(stage==9){
                const int bosses[]={3,5,1,10};
                assert(cpu.id==bosses[r]);
                if(!p&&!i){char file[]="boss0.raw";file[4]+=r;dump(file);}
            }
            int machine=cpu.id,rival=cpu.pilot;
            restart(false);assert(cpu.id==machine&&cpu.pilot==rival);
            restart();assert(cpu.id==machine&&cpu.pilot==rival);

            won=true;advanceMatch();
        }

        assert(state==END);
        for(int count:counts)assert(count==2);
        int x=player.x;player.update(R,cpu.x);
        assert(player.x-x==player.model->speed*(20+pilots[p].agility)/30);
        player.update(U,cpu.x);assert(player.vy<0);
        assert(player.maxHP==player.model->hp*(pilots[p].endurance+25)/35*281/256);
        hit(cpu,1,5,30,-50,&player);
        assert(cpu.maxHP-cpu.hp==(22+pilots[p].power)/2);
        for(int h=0;h<4&&!player.dizzy;h++)player.fatigue(50);
        assert(player.dizzy>0);
    }
    route=chosen=0;oldKeys=0;
    printf("440 ladder and pilot pairings OK\n");
    int coverage=0;
    for(int i=0;i<11;i++)for(int m=0;m<8;m++){
        auto &s=techniques[i][m];if(!s.code)break;
        for(int face:{1,-1}){
            selectScreen(i);restart();state=FIGHT;
            int gap=s.style==GRAB_TECH?36:s.ranged()?55:52;
            player.init(i,160-face*gap/2,face);cpu.init((i+1)%11,160+face*gap/2,-face);
            if(s.air){player.y=-64*256;player.vy=-3*256;}
            if(i==3&&s.style==RUSH_TECH)cpu.y=-45*256;
            player.update(0,cpu.x);
            for(auto c=s.code;*c;c++){
                int keys=(*c<='3'?D:0)|(*c=='1'||*c=='4'?(face==1?L:R):*c=='3'||*c=='6'?(face==1?R:L):0);
                player.update(keys|(c[1]?0:s.key),cpu.x);
            }
            if(player.move!=EXT+m)printf("wrong %d %d got %d\n",i,m,player.move);
            assert(player.move==EXT+m);
            for(int t=0;t<65;t++){
                render();
                if(grabTime){throwStep();continue;}
                strike(player,cpu);advanceShot(player,cpu);
                if(!grabTime)player.update(0,cpu.x);
            }
            if(s.style==WARP_TECH)assert((player.x-cpu.x)*face>0);
            else assert(cpu.hp<cpu.maxHP);
            coverage++;
        }
    }
    assert(coverage==98);
    // Full controller path through jump, overhead catch, release and landing.
    for(int face:{1,-1}){
        chosen=0;selectScreen(0);restart();state=FIGHT;think=200;
        player.init(0,160-40*face,face);cpu.init(1,160+40*face,-face);
        step(0);step(U|(face==1?R:L));
        for(int n=0;n<10;n++)step(0);
        step(D|P);
        for(int n=0;n<40;n++){
            step(0);render();
            if(grabTime==10)dump("spin.raw");
        }
        assert(!grabTime&&cpu.hp==cpu.maxHP-healthLoss(player.driver().damage(50)));
    }
    selectScreen(0);restart();state=FIGHT;think=200;
    player.x=140*256;cpu.x=180*256;
    step(0);step(P);
    for(int n=0;n<12&&!player.connect;n++)step(0);
    assert(player.connect);step(K);
    for(int n=0;n<14&&score.hits<2;n++)step(0);
    assert(score.hits>=2);
    step(START);step(R);dump("moves.raw");step(START);
    for(int i=1;i<=5;i++){
        arena=1;restart();state=FIGHT;player.x=140*256;cpu.x=235*256;
        fx.ticks=i*165+85;char file[]="sp0.raw";file[2]+=i;dump(file);
    }
    chosen=arena=0;
    int total=0;
    for(int bot=0;bot<11;bot++)for(int zone=0;zone<5;zone++){
        selectScreen(bot);arena=zone;restart();state=FIGHT;
        int ticks=0;
        while(state==FIGHT&&ticks<3000){
            step((player.x<cpu.x?R:L)|(ticks%60<30?K:P));
            ticks++;
        }
        total+=ticks;
    }
    printf("55 scripted fights, total ticks %d, mean %.2fs\n",total,total/1650.0);
    arena=0;
    selectScreen(0);dump("menu.raw");step(START);dump("vs.raw");
    while(state==VERSUS||state==INTRO)step(0);dump("game.raw");
    step(START);dump("pause.raw");step(0);step(START);
    for(int level=0;level<3;level++){
        difficulty=level;selectScreen(0);restart();state=FIGHT;
        for(int j=0;j<2500&&state==FIGHT;j++){
            step((player.x<cpu.x?R:L)|P);
            if(j%7==0)render();
        }
        assert(state==RESULT);
    }
    difficulty=1;
    for(int i=0;i<11;i++){
        selectScreen(i);step(0);step(START);
        while(state==VERSUS||state==INTRO)step(0);
        step(START);assert(paused);step(0);step(START);assert(!paused);
        for(int j=0;j<2000&&state==FIGHT;j++){
            step((player.x<cpu.x?R:L)|(j%60<30?K:P));
            if(j%10==0)render();
        }
        printf("match %d health %d %d\n",i,player.hp,cpu.hp);
        assert(state==RESULT&&(!cpu.hp||!player.hp));
    }
    // Walk every frame in the pack and check both mirrored and unmirrored clipping.
    for(int i=0;i<11;i++){
        arena=i%5;
        selectScreen(i);restart();
        for(int m=0;m<21;m++){
            player.set(m);player.x=(i%2?24:296)*256;player.dir=i%2?-1:1;
            for(int t=0;t<player.action().duration;){
                player.tick=t;auto &p=player.pose();
                assert(p.until>t&&p.until<=player.action().duration);
                render();t=p.until;
            }
        }
    }
    arena=0;selectScreen(0);step(0);step(U);assert(player.id==10);
    step(R);assert(route==1&&arena==2);step(D);assert(!player.id&&route==1);
    step(R);assert(route==2&&arena==4);step(0);step(R);assert(route==3);step(0);step(R);assert(route==0);
    step(L);assert(route==3);step(R);assert(route==0);
    step(START);step(MENU);assert(state==SELECT&&song==5);
    restart();
    for(int low=0;low<2;low++){
        player.init(0,130,1);cpu.init(1,170,-1);
        cpu.set(low?LOWBLOCK:BLOCK);
        player.set(low?14:9);
        while(!player.pose().reach){player.tick++;assert(player.tick<player.action().duration);}
        strike(player,cpu);assert(blocked&&cpu.hp==cpu.maxHP);
        cpu.set(IDLE);player.landed=false;strike(player,cpu);assert(cpu.hp<cpu.maxHP);
    }
    restart();
    for(int i=0;i<10;i++){
        assert(stage==i);
        while(state==VERSUS||state==INTRO)step(0);
        cpu.hp=0;step(0);assert(state==RESULT&&won&&slow&&!canFinish);
        while(state==RESULT||state==INTRO)step(0);
        assert(state==FIGHT&&rounds[0]==1);
        cpu.hp=0;step(0);assert(state==RESULT&&won&&canFinish);
        while(state==RESULT||state==NEWS)step(0);
    }
    assert(state==END&&song==6);dump("champ.raw");
    selectScreen(3);stage=6;arena=4;restart();step(0);
    for(int j=0;j<10;j++)step(0);
    step(START);assert(state==INTRO);while(state==INTRO)step(0);
    int rival=cpu.id;rounds[1]=1;player.hp=0;step(0);while(state==RESULT||state==NEWS)step(0);
    assert(state==VERSUS&&losses==1&&stage==6&&arena==4&&cpu.id==rival);
    state=END;
    step(START);assert(state==SELECT);
    for(int i=0;i<3;i++){
        step(0);step(K);assert(state==SELECT&&difficulty==(2+i)%3);
    }
    for(int i=0;i<11;i++)for(int m=0;m<2;m++)for(int dir:{1,-1}){
        selectScreen(i);restart();state=FIGHT;
        player.init(i,160-dir*38,dir);cpu.init((i+1)%11,160+dir*38,-dir);
        auto &sig=specials[i][m];
        player.update(0,cpu.x);
        for(auto c=sig.command;*c;c++){
            int key=(*c<='3'?D:0)|(*c=='1'||*c=='4'?(dir==1?L:R):*c=='3'||*c=='6'?(dir==1?R:L):0);
            player.update(key|(c[1]?0:sig.key),cpu.x);
        }
        assert(player.move==SPECIAL+m);
        for(int t=0;t<80;t++){
            render();strike(player,cpu);advanceShot(player,cpu);
            player.update(0,cpu.x);
        }
        printf("special %d %d facing %d damage %d\n",i,m,dir,cpu.maxHP-cpu.hp);
        assert(cpu.hp<cpu.maxHP&&player.move==IDLE);
    }
    for(int zone=0;zone<5;zone++){
        selectScreen(0);arena=zone;restart();state=FIGHT;
        int pos[]={160,158,28,160,160};
        player.x=pos[arena]*256;
        cpu.x=290*256;
        for(int t=1;t<165;t++){
            zoneStep();fx.drift();render();
            if(t==83){char path[]="zone0.raw";path[4]+=arena;dump(path);}
        }
        assert((player.hp<player.maxHP)==(arena>0));
        if(arena==1){
            player.init(0,158,1);player.y=-90*256;fx={};
            for(int t=0;t<150;t++)zoneStep();
            assert(player.hp==player.maxHP);
        }
    }
    arena=0;restart();state=FIGHT;hit(cpu,1,5,34,-50);fx.drift();fx.drift();fx.drift();fx.drift();dump("burst.raw");
    cpu.set(BLOCK);hit(cpu,1,5,10,-50);
    for(;spark;spark--)render();
    assert(fx.head>20);for(int i=0;i<30;i++)fx.drift();
    for(auto &b:fx.bits)assert(!b.life);
    for(int id=0;id<11;id++)for(int face:{1,-1}){
        selectScreen(id);restart();state=FIGHT;
        player.x=(160-face*21)*256;cpu.x=(160+face*21)*256;
        step(0);player.init(id,160-face*21,face);cpu.init((id+1)%11,160+face*21,-face);
        step(P|(face>0?R:L));assert(grabTime);
        while(grabTime){step(0);render();if(id==0&&grabTime==14)dump("throw.raw");}
        assert(cpu.hp==cpu.maxHP-healthLoss(player.driver().damage(45))&&cpu.fallen);
        for(int kick:{14,16,18}){
            player.init(id,160-face*19,face);cpu.init((id+1)%11,160+face*19,-face);
            player.set(kick);
            for(;player.tick<player.action().duration&&!cpu.fallen;player.tick++)strike(player,cpu);
            assert(cpu.fallen);
            for(int j=0;j<19;j++)cpu.update(0,player.x,false);
            assert(cpu.safe&&cpu.move==IDLE);
        }
        restart();state=FIGHT;rounds[0]=1;cpu.hp=0;step(0);
        while(slow){step(0);render();}
        assert(canFinish);step(P);assert(state==SCRAPPING);
        for(int t=0;t<88;t++){
            step(t==15?K:0);render();if(!id&&t==30)dump("scrap.raw");
        }
        assert(state==DESTROYING);
        while(state==DESTROYING){step(0);render();if(!id&&age==63)dump("destroy.raw");}
        assert(state==RESULT&&!canFinish);
    }
    selectScreen(0);restart();state=FIGHT;clockTicks=1;step(0);
    assert(state==RESULT&&drawRound&&!rounds[0]&&!rounds[1]);
    while(state!=FIGHT)step(0);
    player.hp=0;step(0);while(state!=FIGHT)step(0);
    cpu.hp=0;step(0);while(state!=FIGHT)step(0);
    assert(rounds[0]==1&&rounds[1]==1);
    cpu.hp=0;step(0);while(slow)step(0);step(START);
    assert(state==NEWS);while(state==NEWS)step(0);
    assert(stage==1&&state==VERSUS);
    chosen=0;selectScreen(0);restart();difficulty=1;
    score.contact(player,9);score.contact(player,9);
    assert(score.total==1280&&score.hits==2);
    score.interrupt();assert(score.total==6400);
    score.beginMatch();score.contact(player,9);
    won=true;drawRound=false;score.endRound();
    assert(score.perfect==160000&&score.vitality==160000);
    score.finish(true);int held=score.total;score.finish(false);
    assert(score.total==held&&score.bonus==160000);
    cpu.init(1,237,-1,1);player.init(0,83,1,0);
    state=VERSUS;age=0;dump("taunt.raw");age=105;dump("reply.raw");
    state=FIGHT;rounds[0]=1;cpu.hp=0;step(0);
    while(slow){render();step(0);}
    for(int i=0;i<10;i++){step(0);render();}
    step(START);assert(state==NEWS);age=20;dump("news.raw");
    for(int i=0;i<48;i++){
        score.report=242+i;score.page=0;age=i%12+84;render();
        char buf[256];reportText(buf,sizeof buf,score.report);assert(!strchr(buf,126));
    }
    for(int i=0;i<10;i++)for(int j=0;j<11;j++){
        state=VERSUS;player.pilot=i;cpu.pilot=j;age=10;render();age=110;render();
    }
    selectScreen(0);score.total=99000;restart();state=FIGHT;
    rounds[1]=1;score.contact(player,9);player.hp=0;step(0);
    while(state==RESULT)step(0);
    assert(state==NEWS&&score.total>99000);
    while(state==NEWS)step(0);
    assert(state==VERSUS&&score.total==99000&&stage==0);
    score.contact(player,9);score.interrupt();int kept=score.total;
    won=true;score.newscast();while(state==NEWS)step(0);
    assert(score.total==kept&&stage==1);
    printf("Dialogue, newsroom, scoring passed\n");
    for(int t=0;t<7;t++){
        effect=-1;song=t;int peak=0;
        for(int k=0;k<860;k++){
            int16_t wave[256];mix(wave,256);
            for(auto v:wave)if(abs(v)>peak)peak=abs(v);
        }
        printf("track %d peak %d\n",t,peak);
        if(!peak)return 1;
    }
}
