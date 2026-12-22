// OpenOMF src/resources/pilots.c and single-player har.c. The cabinet
// retains its global damage reduction, 30 Hz movement and simplified stun.
struct Pilot {
    const char *name;
    int power,agility,endurance;
    int damage(int base)const{return base*(power+20)/30+1;}
    int health(int base)const{return (base*(endurance+25)/35)*281/256;}
    int speed(int base)const{return base*(agility+20)/30;}
    int jump(int base)const{return base*(agility+35)*216/(45*256);}
};
static constexpr Pilot pilots[]={
    {"CRYSTAL",5,16,9},{"STEFFAN",13,9,8},{"MILANO",7,20,4},
    {"CHRISTIAN",9,7,15},{"SHIRRO",20,1,8},{"JEAN PAUL",9,10,11},
    {"IBRAHIM",10,1,20},{"ANGEL",7,10,13},{"COSSETTE",14,8,8},
    {"RAVEN",14,4,12},{"KREISSACK",16,15,16}
};
#include "colours.h"
static int chosen,route;
struct Ladder {const char *name;uint8_t zones[10];};
static constexpr Ladder ladders[]={
    {"NORTH AMERICAN OPEN",{0,1,2,4,3,1,4,2,3,0}},
    {"KATUSHAI CHALLENGE",{2,4,0,3,1,4,3,0,1,2}},
    {"WAR INVITATIONAL",{4,3,1,2,0,3,2,1,0,4}},
    {"WORLD CHAMPIONSHIP",{1,2,4,0,3,2,1,3,4,0}}
};
struct Rival {Pilot driver;int robot,sex;};
struct Pic{uint32_t offset;uint16_t size;uint8_t w,h;};
static uint8_t *tour;
#include "roster.h"
static const Pic &photo(int id){return ((const Pic*)tour)[id-11];}
static const uint16_t *paint(int id){
    return id<11?pilotColours[id]:(const uint16_t*)(tour+photo(id).offset-96);
}
