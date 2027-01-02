#include "rib.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace cast;

namespace floor13 {
constexpr float FPS = 24.0f;
const V INK = gray(7), COAL = gray(19), DARK = gray(31);
const V PAPER_TONE = gray(208), WALL_TONE = gray(139), STEEL_TONE = gray(88);
const V LED = rgb(0xff5b42), COLD = rgb(0xb8c9d2);

float ease(float a, float b, float t) { return S(a,b,t); }
float clamp01(float x) { return sat(x); }

void ledBar(Stage& s, V p, V half, V colour) {
    box(s,p,half,colour,LAMP,2);
}

void digit(Stage& s, float cx, float cy, float z, int value, float scale, V colour) {
    static const int map[10][7] = {
        {1,1,1,1,1,1,0},{0,1,1,0,0,0,0},{1,1,0,1,1,0,1},
        {1,1,1,1,0,0,1},{0,1,1,0,0,1,1},{1,0,1,1,0,1,1},
        {1,0,1,1,1,1,1},{1,1,1,0,0,0,0},{1,1,1,1,1,1,1},
        {1,1,1,1,0,1,1}
    };
    const float w=42*scale, h=76*scale, th=5.4f*scale, depth=2.4f*scale;
    const float yTop=cy+h*.5f-th*.5f, yMid=cy, yBot=cy-h*.5f+th*.5f;
    if(map[value][0])ledBar(s,{cx,yTop,z},{w*.5f,th*.5f,depth},colour);
    if(map[value][1])ledBar(s,{cx+w*.5f-th*.5f,cy+h*.25f,z},{th*.5f,h*.25f,depth},colour);
    if(map[value][2])ledBar(s,{cx+w*.5f-th*.5f,cy-h*.25f,z},{th*.5f,h*.25f,depth},colour);
    if(map[value][3])ledBar(s,{cx,yBot,z},{w*.5f,th*.5f,depth},colour);
    if(map[value][4])ledBar(s,{cx-w*.5f+th*.5f,cy-h*.25f,z},{th*.5f,h*.25f,depth},colour);
    if(map[value][5])ledBar(s,{cx-w*.5f+th*.5f,cy+h*.25f,z},{th*.5f,h*.25f,depth},colour);
    if(map[value][6])ledBar(s,{cx,yMid,z},{w*.5f,th*.5f,depth},colour);
}

void floorDisplay(Stage& s, float t, float flicker) {
    // Mounted above the left door leaf, on the camera-facing side of the door.
    box(s,{-650,2750,70},{270,112,17},gray(17),STEEL,2);
    box(s,{-650,2750,89},{245,95,5},gray(5),LAMP,2);
    int floor=(t>7.1f && t<28.1f)?13:12;
    V glow=LED*(.52f+.48f*flicker);
    digit(s,-705,2750,101,floor/10,1.12f,glow);
    digit(s,-595,2750,101,floor%10,1.12f,glow);
    if(flicker>.2f) s.egg({-650,2652,101},{5,5,2},glow,LAMP,8,5);
}

void cabin(Stage& s) {
    // Elevator interior. Steel panels have narrow seams and a scuffed sill.
    panel(s,{0,-20,1450},X*940,Z*1600,gray(57),FLOOR,18,28);
    panel(s,{0,3000,1450},X*940,Z*1600,gray(43),STEEL,18,24);
    panel(s,{-940,1500,1450},Z*1600,Y*1500,gray(69),STEEL,20,24);
    panel(s,{940,1500,1450},Z*1600,Y*1500,gray(69),STEEL,20,24);
    panel(s,{0,1500,3050},X*940,Y*1500,gray(51),STEEL,22,24);
    for(int i=0;i<8;i++) {
        float z=170+360*i;
        rail(s,{-930,0,z},{-930,3000,z},8,20,gray(112),IRON);
        rail(s,{930,0,z},{930,3000,z},8,20,gray(112),IRON);
    }
    panel(s,{0,1540,3030},X*600,Y*1120,gray(31),MIRROR,8,16);
    panel(s,{923,1540,1450},Z*560,Y*1060,gray(28),MIRROR,10,16);
    rail(s,{-610,420,3002},{610,420,3002},17,25,gray(133),METAL);
    rail(s,{-610,2700,3002},{610,2700,3002},17,25,gray(133),METAL);
    // A narrow mirror divider gives the final reflection a hard vertical axis.
    rail(s,{0,420,2995},{0,2700,2995},8,14,gray(104),METAL);
    for(int i=0;i<3;i++) {
        float y=2700+i*75;
        rail(s,{-900,y,1700},{900,y,1700},3,7,gray(101),STEEL);
    }
    box(s,{0,2885,1050},{360,32,110},gray(195),LAMP,4);
    // Scuffed threshold.
    rail(s,{-820,65,-35},{820,65,-35},24,32,gray(141),METAL);
}

void elevatorDoors(Stage& s, float t) {
    float opening=ease(10.2f,12.3f,t)*(1-ease(26.25f,27.65f,t));
    // A backing slab is visible only while the doors are shut. Keeping it after
    // the doors slide apart would occlude the entire corridor and hide the reveal.
    if(opening<0.02f) panel(s,{0,1500,-80},X*1060,Y*1500,gray(108),STEEL,18,24);
    float shift=opening*690;
    box(s,{-380-shift,1500,-23},{382,1450,52},gray(38),STEEL,5);
    box(s,{ 380+shift,1500,-23},{382,1450,52},gray(44),STEEL,5);
    for(float x:{-770.f,770.f}) {
        rail(s,{x,0,-2},{x,3000,-2},19,52,gray(147),METAL);
    }
    rail(s,{-780,2960,-2},{780,2960,-2},22,48,gray(151),METAL);
    rail(s,{-780,55,-2},{780,55,-2},22,48,gray(123),METAL);
    floorDisplay(s,t,1-.78f*window(7.7f,8.2f,9.7f,10.1f,t));
}

void corridor(Stage& s, float t) {
    // Alternating skewed wall bays: each jamb leans on its own vanishing point.
    // This carries the selected German Expressionist construction into the lift hall.
    panel(s,{0,-18,-6900},X*1450,Z*6750,gray(72),FLOOR,25,52);
    panel(s,{0,3060,-6900},X*1450,Z*6750,gray(56),STONE,25,52);
    panel(s,{0,1510,-12120},X*1450,Y*1510,gray(45),STONE,20,28);
    for(int j=0;j<8;j++) {
        const float z0=-260.f-j*1620.f;
        const float bend=(j%2==0?1.f:-1.f)*.235f;
        for(float side:{-1.f,1.f}) {
            s.grid(16,26,PLASTER,gray(j%2?126:151),1620,3000,[&](float u,float v) {
                float y=3000*v;
                float z=z0-1620*u;
                float x=side*1435.f + bend*(y-1500.f) + side*28.f*sn(u*pi);
                return V(x,y,z);
            });
            // Each bay has a deep-set service door and a lintel that disagrees with its neighbour.
            float zc=z0-810.f;
            float lean=bend*2200.f;
            V doorCentre(side*1375.f+lean*.15f,1180,zc);
            panel(s,doorCentre,Z*360,Y*1080,gray(53+((j*13)%18)),WOOD,13,24);
            for(float q:{-1.f,1.f}) {
                V jambA(side*1372.f+bend*(-1350)+q*360,0,zc);
                V jambB(side*1372.f+bend*(1350)+q*360,2390,zc);
                rail(s,jambA,jambB,24,36,gray(28),IRON);
            }
            rail(s,{side*1370.f+bend*1350,2390,zc},{side*1370.f-bend*1350,2390,zc},28,42,gray(42),IRON);
            rail(s,{side*1370.f+bend*1350,0,zc},{side*1370.f-bend*1350,0,zc},20,32,gray(37),IRON);
            for(int k=0;k<3;k++) {
                float zz=zc-220.f+k*220.f;
                rail(s,{side*1410.f,260,zz},{side*1410.f,2180,zz},3,5,gray(112),IRON);
            }
        }
        // The arch ribs span the hall but their endpoints rise and fall between bays.
        float z=z0-50;
        float slope=(j%2==0?1.f:-1.f)*180.f;
        rail(s,{-1390,2960-slope,z},{1390,2960+slope,z},34,46,gray(36),IRON);
        rail(s,{-1390,3025-slope,z},{1390,3025+slope,z},10,20,gray(112),METAL);
        rail(s,{-1400,80,z},{1400,80,z},14,19,gray(43),IRON);
        // Narrow ceiling fixtures and floor seams become smaller into the distance.
        box(s,{0,2938,z-690},{175,23,53},gray(207),LAMP,3);
        rail(s,{-1320,5,z-690},{1320,5,z-690},4,8,gray(119),STONE);
    }
    // Lift reveal light, then a weaker light at the far end of the impossible hall.
    float reveal=ease(11.2f,13.7f,t);
    box(s,{0,2860,-850},{235,25,70},gray(220*(.62f+.38f*reveal)),LAMP,3);
    box(s,{0,2845,-10500},{120,18,50},gray(180),LAMP,3);
}

void figure(Stage& s, V base, float walk, float armUp, float turn, bool ghost=false) {
    float phase=walk*tau;
    float stride=ghost?0.f:sin(phase)*86.f;
    float lift=ghost?0.f:pos(cos(phase))*42.f;
    V coat=ghost?gray(6):gray(28);
    V trim=ghost?gray(9):gray(66);
    V hip=base+V(0,820,0), chest=base+V(0,1270,0);
    // Scalloped coat hem, built as a continuous surface rather than a flat cut-out.
    s.grid(36,18,CLOTH,[&](float u,float v) {
        float a=tau*u;
        float y=390+v*1050;
        float width=ghost?178.f:178.f+8*sn(3*a+walk*2);
        float depth=ghost?104.f:145.f+12*sn(5*a+walk);
        float flare=(1-v);
        V p=base+V(sn(a)*(width+48*flare),y,cs(a)*(depth+26*flare));
        p.x-=turn*28*v;
        p.z+=turn*32*v;
        return Point(p,coat*(.93f+.06f*sn(7*a+v*4)),u*700,v*1050);
    },true);
    s.egg(hip,{190,320,154},coat,CLOTH,24,18);
    s.egg(chest,{220,390,145},ghost?gray(8):gray(32),CLOTH,28,20,pose({},turn*.08f,0,turn*.025f));
    // A dark collar and a small pale shirt line break the silhouette at the neck.
    s.egg(base+V(0,1515,0),{89,66,91},trim,LEATHER,20,12);
    s.egg(base+V(0,1760,0),{112,143,105},ghost?gray(5):gray(168),FACE,30,22,pose({},turn*.25f,0,0));
    s.egg(base+V(0,1874,12),{118,66,105},ghost?gray(4):gray(22),HAIR,26,15);
    // Back-of-head strands catch the hard side light.
    for(int i=0;i<7;i++) {
        float x=(i-3)*26.f;
        s.stick(base+V(x,1882,70),base+V(x*1.16f,1770,92),3.4f,ghost?gray(4):gray(48),HAIR,7);
    }
    for(float side:{-1.f,1.f}) {
        float swing=ghost?0.f:side*stride;
        V hipA=hip+V(side*103,-50,0);
        V knee=base+V(side*125,430+lift*.35f,swing*.55f);
        V ankle=base+V(side*138,95+lift,swing);
        s.stick(hipA,knee,62,coat,CLOTH,13);
        s.stick(knee,ankle,48,ghost?gray(5):gray(36),CLOTH,13);
        s.egg(ankle+V(0,-28,60),{93,43,145},ghost?gray(5):gray(12),LEATHER,18,10);
        V shoulder=chest+V(side*203,100,0);
        V elbow=base+V(side*(278+25*armUp),1040+armUp*245,16+side*20);
        V wrist=base+V(side*(305+62*armUp),860+armUp*650,50);
        s.stick(shoulder,elbow,58,coat,CLOTH,14);
        s.egg(elbow,{58,60,60},coat,CLOTH,14,9);
        s.stick(elbow,wrist,43,coat,CLOTH,14);
        s.egg(wrist,{43,51,43},ghost?gray(5):gray(151),FACE,13,8);
    }
}

void shadowTwin(Stage& s,float t) {
    // Black wall-shadow is deliberately separated from the person: it moves first.
    float approach=ease(23.0f,27.0f,t);
    float z=-7200+3400*approach;
    float raise=ease(18.6f,20.8f,t);
    Frame wall=vertical({1400,0,z},Y,X);
    auto P=[&](float x,float y,float d=0){return wall(x,y,d);};
    V ink=gray(5);
    s.egg(P(0,1770,18),{118,155,8},ink,LAMP,25,18,wall);
    s.egg(P(0,1230,18),{145,360,8},ink,LAMP,26,20,wall);
    for(float side:{-1.f,1.f}) {
        V shoulder=P(side*128,1460,22);
        V elbow=P(side*(200+35*raise),1320+raise*240,22);
        V hand=P(side*(218+70*raise),1190+raise*600,22);
        s.stick(shoulder,elbow,30,ink,LAMP,12);
        s.stick(elbow,hand,22,ink,LAMP,12);
        V leg=P(side*80,890,22);
        s.stick(P(side*70,1050,22),leg,33,ink,LAMP,12);
        s.stick(leg,P(side*100,70,22),25,ink,LAMP,12);
    }
}

void atmosphere(Stage& s,float t,int frame) {
    // Dust caught in the light; deterministic, so rerenders have identical motion.
    for(int i=0;i<38;i++) {
        float x=randpm(i,7)*940;
        float y=300+noise(i,11)*2450;
        float z=-600-noise(i,13)*10600;
        float drift=sn(t*.37f+i*1.71f)*28;
        float r=2.2f+noise(i,9)*3.7f;
        s.egg({x+drift,y,z},{r,r*1.5f,r},gray(90+noise(i,21)*70),DUST,7,5);
    }
    float flicker=1-.7f*(window(7.72f,7.82f,7.94f,8.02f,t)+window(9.08f,9.12f,9.28f,9.34f,t));
    for(int j=0;j<5;j++) {
        float z=-900-j*1960.f;
        s.egg({0,2860,z},{150,22,55},gray(170*flicker),LAMP,16,8);
    }
}

void scene(Stage& s,float t,int frame) {
    s.def=gray(5);
    cabin(s);
    corridor(s,t);
    elevatorDoors(s,t);
    atmosphere(s,t,frame);
    float out=ease(12.2f,14.8f,t);
    float walk=ease(13.2f,19.3f,t);
    float retreat=ease(26.0f,28.1f,t);
    float heroZ=1200-3100*walk+3100*retreat;
    float heroTurn=ease(21.2f,23.7f,t);
    float heroArm=ease(22.2f,24.4f,t);
    figure(s,{0,0,heroZ},walk*2.6f,heroArm,heroTurn,false);
    shadowTwin(s,t);
    // A second, almost lost silhouette remains in the mirror after the doors close.
    if(t>27.4f) {
        float fade=ease(27.4f,29.2f,t);
        // The mirror's reflective face points into the cabin (-X). Build every
        // reflected body part in its local plane so none of the limbs drift off it.
        Frame mirror=vertical({920,0,1450},Y,-X);
        auto M=[&](float x,float y,float depth=14.f){return mirror(x,y,depth);};
        s.egg(M(0,1760),{100,140,7},gray(8)*fade,LAMP,22,16,mirror);
        s.egg(M(0,1220),{130,330,7},gray(8)*fade,LAMP,22,16,mirror);
        for(float d:{-1.f,1.f}) {
            s.stick(M(d*120,1450),M(d*205,1110),23,gray(8)*fade,LAMP,11);
            s.stick(M(d*72,980),M(d*95,90),27,gray(8)*fade,LAMP,11);
        }
    }
    float tilt=.012f+.07f*ease(18,23,t)-.06f*ease(27,29,t);
    float cameraZ=min(2700.f,heroZ+2550.f);
    float cameraX=42*sn(t*.41f)+((t>7.5f&&t<10.f)?12*sn(t*17):0);
    float cameraScale=1.48f;
    V eye,focus;
    if(t<10.2f) {
        eye={cameraX,1640,2700};
        focus={0,1510,-1250};
    } else if(t<27.7f) {
        eye={cameraX,1650,cameraZ};
        focus={-90*heroTurn,1510,heroZ-2050};
    } else {
        // Retreat into the lift for the last image; keep the wrong shadow in the mirror.
        // Offset the final view so the protagonist stays left of the visible
        // side mirror; the wider lens keeps both in the portrait composition.
        eye={600,1650,2700};
        focus={300,1540,-350};
        cameraScale=.9f;
        tilt=-.025f;
    }
    s.cam=View(s.W,s.H,eye,focus,cameraScale,Y+X*tilt);
    V lampPos={-850,2700,1200};
    s.shadows(768,lampPos,{0,1100,-4700},1.05f);
    Lighting light{s};
    light.key=V(.89f,.82f,.71f);
    light.sky=V(.17f,.18f,.22f);
    light.bounce=V(.085f,.072f,.067f);
    light.rim=V(.22f,.23f,.27f);
    light.edge=unit(V(.55f,.39f,-.82f));
    light.ao=.35f;
    light.bias=1.55f;
    light.soft=1.0f;
    light.exp=1.04f;
    s.develop([&](Surface a,int x,int y) {
        auto [p,n,c,view,u,v,m]=a;
        if(m==LAMP||m==GLINT||m==DUST) {
            if(m==DUST)return c*.68f;
            return c;
        }
        float vis=s.visibility(p,1.55f);
        V l=unit(lampPos-p);
        float diffuse=pos(dot(n,l));
        float fill=.17f+.53f*pos(n.y)*.35f;
        float spec=pow16(sat(dot(n,unit(l+view))));
        float edge=pow8(sat(dot(n,unit(V(-.68f,.29f,-.67f)))));
        float grain=.94f+.06f*field(u*.043f,v*.043f);
        float value=(fill+diffuse*vis*.89f+edge*.12f)*grain;
        if(m==STEEL||m==METAL||m==IRON)value+=spec*.34f*vis;
        if(m==MIRROR)value*=.63f;
        if(m==FLOOR)value*=.78f;
        if(m==PLASTER||m==STONE)value*=.97f;
        V out=c*value;
        if(m==MIRROR)out+=gray(12+22*edge);
        return out;
    });
    printFilm(s,3.2f,0,.47f,1.12f,3.0f,V(1.0f,.99f,.97f));
    // A deliberate exposure loss before the cut to black.
    float fade=1-ease(29.2f,30.0f,t);
    for(auto& c:s.color)c*=fade;
}
} // namespace floor13

int main(int argc,char** argv) {
    if(argc!=6) return 64;
    const int width=std::atoi(argv[1]);
    const int height=std::atoi(argv[2]);
    const int first=std::atoi(argv[3]);
    const int count=std::atoi(argv[4]);
    const int total=std::atoi(argv[5]);
    if(width<64||height<64||first<0||count<1||total<1||first+count>total||total>24*180) return 65;
    if(width*16!=height*9) return 66;
    for(int i=0;i<count;i++) {
        int frame=first+i;
        float t=float(frame)/floor13::FPS;
        Stage s(width,height,1,t,'d');
        floor13::scene(s,t,frame);
        s.emit();
    }
    return 0;
}
