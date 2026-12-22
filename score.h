// DOS move point table and OpenOMF's single-player bonus values.
// A short input window replaces desktop combo callbacks.
static uint8_t *news;
static uint16_t *captures;
static bool loadNews(FILE *f){
    if(!readBank(f,news,91073,0xc03a59b2))return false;
#ifdef OMF_HOST
    captures=(uint16_t*)calloc(2*140*100,2);
#else
    captures=(uint16_t*)heap_caps_calloc(2*140*100,2,MALLOC_CAP_SPIRAM);
#endif
    return true;
}
static const char *entry(int i){
    return (const char*)news+((const uint32_t*)(news+64800))[i];
}
struct ArcadeScore {
    int total,start,hits,combo,window,streak,run,bonus,best,finisher,perfect,vitality;
    int page,report;
    bool captured[2];
    int scale(int n)const{return n*(difficulty+1)*2/5;}
    void cashCombo(){
        if(hits>=2)total+=4*combo;
        hits=combo=window=0;
    }
    void interrupt(){
        cashCombo();
        if(streak>=4)total+=run;
        run=streak=0;
    }
    void contact(const Bot &a,int move){
        if(&a!=&player){interrupt();return;}
        if(!news||move<9||(move>25&&move<EXT))return;
        int points=scale((move>=EXT?techniques[a.id][move-EXT].points:news[64512+a.id*26+move])*400);
        if(!points)return;
        total+=points;combo+=points;run+=points;hits++;streak++;
        if(hits>best)best=hits;
        window=18;
    }
    void endRound(){
        interrupt();
        perfect=vitality=0;
        if(won&&!drawRound){
            if(player.hp==player.maxHP)perfect=scale(200000);
            vitality=scale(200000)*(100*player.hp/player.maxHP)/100;
            total+=perfect+vitality;
        }
    }
    void finish(bool destroy){
        if(finisher)return;
        finisher=destroy?2:1;
        bonus=scale(destroy?200000:100000);total+=bonus;
    }
    void beginMatch(){
        int keep=total;*this={};start=total=keep;
    }
    void newscast(){
        const Bot &winner=won?player:cpu;
        int pct=100*winner.hp/winner.maxHP;
        int tier=pct>75?0:pct>50?1:pct>25?2:3;
        report=242+(won?0:24)+tier*6+2*randomInt(3);
        state=NEWS;age=page=0;
    }
};
static ArcadeScore score;
static void advanceMatch(){
    if(won&&++stage==10){state=END;song=6;return;}
    if(won)arena=ladders[route].zones[stage];
    else score.total=score.start;
    restart();
}
