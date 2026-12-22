#ifndef OMF_HOST
extern "C" void cabinet_omf(const char *path){
    using namespace omf;
    FILE *file=fopen(path,"rb");
    bool ok=load(file);
    if(file)fclose(file);
    if(ok&&!loadAttacks(fopen("/card/roms/dos/omf-attack1.dat","rb")))
        rg_gui_alert("One Must Fall","Missing or damaged move data");
    if(ok&&!loadVS(fopen("/card/roms/dos/omf-vs1.dat","rb")))
        rg_gui_alert("One Must Fall","Missing or damaged VS portraits");
    if(ok&&!loadZones(fopen("/card/roms/dos/omf-zones1.dat","rb")))
        rg_gui_alert("One Must Fall","Missing or damaged arena data");
    if(ok&&!loadFinish(fopen("/card/roms/dos/omf-finish1.dat","rb")))
        rg_gui_alert("One Must Fall","Missing throw and finisher data");
    if(ok&&!loadNews(fopen("/card/roms/dos/omf-news1.dat","rb")))
        rg_gui_alert("One Must Fall","Missing or damaged newsroom data");
    if(ok&&!loadTour(fopen("/card/roms/dos/omf-tour1.dat","rb"))){
        rg_gui_alert("One Must Fall","Missing or damaged tournament data");
        rg_system_exit();return;
    }
    auto frame=rg_surface_create(320,240,RG_PIXEL_565_LE,MEM_SLOW);
    if(!ok||!frame||!rg_task_create("omf_mix",audio,nullptr,12288,RG_TASK_PRIORITY_4,1)){
        rg_gui_alert("One Must Fall 2097",!ok?"Missing or invalid OMF pack":"Not enough memory");
        rg_system_exit();return;
    }
    screen=(uint16_t*)frame->data;
    rg_system_set_tick_rate(30);
    seed=uint32_t(rg_system_timer())|1u;
    selectScreen(0);state=PILOT;
    int64_t next=rg_system_timer();
    oldKeys=255;
    for(;;){
        auto now=rg_system_timer();
        if(now<next){rg_task_delay(1);continue;}
        if(now-next>100000)next=now;
        next+=33333;
        unsigned pad=rg_input_read_gamepad();
        if(state==FIGHT&&!paused){
            if(pad&RG_KEY_L)pad|=RG_KEY_A;
            if(pad&RG_KEY_R)pad|=RG_KEY_B;
        }
        int keys=0;
        static const int map[]={RG_KEY_LEFT,RG_KEY_RIGHT,RG_KEY_UP,RG_KEY_DOWN,RG_KEY_A,RG_KEY_B,RG_KEY_START,RG_KEY_MENU};
        for(int i=0;i<8;i++)if(pad&map[i])keys|=1<<i;
        step(keys);
        if(next>rg_system_timer()){
            rg_display_sync(true);
            render();
            rg_display_submit(frame,0);
        }
        rg_system_tick(0);
    }
}
#endif
