static void caption(const char *s,int y,int color){
    for(int row=0;*s&&row<5;row++){
        int n=strlen(s);
        if(n>38){
            n=38;while(n&&s[n]!=' ')n--;
            if(!n)n=38;
        }
        char line[39];memcpy(line,s,n);line[n]=0;
        label(160,y+row*11,line,color);
        s+=n;while(*s==' ')s++;
    }
}
static void reportText(char *out,int size,int index){
    bool f=player.pilot==0||player.pilot==7||player.pilot==8;
    bool g=cpu.pilot>=11?roster[cpu.pilot-11].sex:cpu.pilot==0||cpu.pilot==7||cpu.pilot==8;
    const char *field[]={"",player.driver().name,cpu.driver().name,names[player.id],names[cpu.id],
        arenas[arena],f?"HER":"HIS",f?"HER":"HIM",f?"SHE":"HE",g?"HER":"HIS",g?"HER":"HIM",g?"SHE":"HE"};
    const char *s=entry(index);
    int n=0;
    while(*s&&n<size-1){
        if(*s!='~'){out[n++]=*s++;continue;}
        int id=0;s++;
        while(*s>='0'&&*s<='9')id=id*10+*s++-'0';
        if(id<12)for(const char *p=field[id];*p&&n<size-1;p++)out[n++]=*p;
    }
    out[n]=0;
}
static void capture(int which){
    if(!captures||score.captured[which])return;
    auto dest=captures+which*14000;
    for(int y=0;y<100;y++)for(int x=0;x<140;x++)dest[y*140+x]=screen[(20+y*2)*320+20+2*x];
    score.captured[which]=true;
}
static void newsroom(){
    auto pal=(const uint16_t*)news;
    for(int i=0;i<64000;i++)screen[i+6400]=pal[news[512+i]];
    int page=score.page;
    for(int j=0;j<2;j++){
        if(!j&&age%96<88)continue;
        if(j&&age%14<4)continue;
        int id=291+j*2+(age/4)%2;
        auto p=(const uint8_t*)entry(id);
        int x=p[0]+256*p[1],y=20+p[2]+256*p[3];p+=4;
        while(p<(const uint8_t*)entry(id+1)){
            int col=x+p[0],row=y+p[1],n=p[2];p+=3;
            for(int i=0;i<n;i++)if(unsigned(col+i)<320&&unsigned(row)<240)
                screen[row*320+col+i]=pal[p[i]];
            p+=n;
        }
    }
    int shot=(page==0?1:0);
    if(!score.captured[shot])shot=1-shot;
    if(captures&&score.captured[shot])for(int y=0;y<100;y++)
        memcpy(screen+(y+35)*320+165,captures+shot*14000+y*140,280);
    box(0,0,320,20,navy);box(0,153,320,87,navy);box(0,153,320,2,ice);
    label(48,6,"WRDE NEWS",ice);
    char buf[256];
    snprintf(buf,sizeof buf,"%s %d-%d %s",player.driver().name,rounds[0],rounds[1],cpu.driver().name);
    label(204,6,buf,white);
    reportText(buf,sizeof buf,page==2?290:score.report+page);
    caption(buf,160,white);
    box(0,138,320,15,navy);
    if(score.finisher)snprintf(buf,sizeof buf,"%s BONUS %d",score.finisher==2?"DESTRUCTION":"SCRAP",score.bonus);
    else snprintf(buf,sizeof buf,"MATCH %d   BEST COMBO %d",score.total-score.start,score.best);
    label(160,142,buf,gold);
    snprintf(buf,sizeof buf,"SCORE %d",score.total);label(78,226,buf,gold);
    label(238,226,"A NEXT  START SKIP",ice);
}
