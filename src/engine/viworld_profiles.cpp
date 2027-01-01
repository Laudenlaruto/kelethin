// VIWorld::SetProfiles: the looks of the kinds of terrain.
#include "viworld.h"

int VIWorld::SetProfiles()
{
    profiles[0].nearClip = 250.0f;
    profiles[0].farClip = 800.0f;
    profiles[0].color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    profiles[0].sky = VIAtmosphere::SKY_1;
    profiles[0].density = 1.0f;
    profiles[0].weather = (VIAtmosphere::WXTYPE)9;
    profiles[0].lavastorm = 0.0f;

    profiles[1].nearClip = 0.0f;
    profiles[1].farClip = 400.0f;
    profiles[1].color = VIColor32(210, 230, 180);
    profiles[1].sky = VIAtmosphere::SKY_1;
    profiles[1].density = 1.0f;
    profiles[1].weather = (VIAtmosphere::WXTYPE)4;
    profiles[1].lavastorm = 0.0f;

    profiles[2].nearClip = 250.0f;
    profiles[2].farClip = 800.0f;
    profiles[2].color = VIColor32(227, 247, 247);
    profiles[2].sky = VIAtmosphere::SKY_0;
    profiles[2].density = 1.0f;
    profiles[2].weather = (VIAtmosphere::WXTYPE)6;
    profiles[2].lavastorm = 0.0f;

    profiles[3].nearClip = 250.0f;
    profiles[3].farClip = 800.0f;
    profiles[3].color = VIColor32(233, 218, 166);
    profiles[3].sky = VIAtmosphere::SKY_0;
    profiles[3].density = 1.0f;
    profiles[3].weather = (VIAtmosphere::WXTYPE)3;
    profiles[3].lavastorm = 0.0f;

    profiles[4].nearClip = 150.0f;
    profiles[4].farClip = 800.0f;
    profiles[4].color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    profiles[4].sky = VIAtmosphere::SKY_2;
    profiles[4].density = 0.5f;
    profiles[4].weather = (VIAtmosphere::WXTYPE)5;
    profiles[4].lavastorm = 0.0f;

    profiles[5].nearClip = 0.0f;
    profiles[5].farClip = 400.0f;
    profiles[5].color = VIColor32(90, 140, 65);
    profiles[5].sky = VIAtmosphere::SKY_0;
    profiles[5].density = 1.0f;
    profiles[5].weather = (VIAtmosphere::WXTYPE)7;
    profiles[5].lavastorm = 0.0f;

    profiles[6].nearClip = 0.0f;
    profiles[6].farClip = 350.0f;
    profiles[6].color = VIColor32(140, 170, 120);
    profiles[6].sky = VIAtmosphere::SKY_2;
    profiles[6].density = 0.5f;
    profiles[6].weather = (VIAtmosphere::WXTYPE)10;
    profiles[6].lavastorm = 0.0f;

    profiles[7].nearClip = 250.0f;
    profiles[7].farClip = 800.0f;
    profiles[7].color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    profiles[7].sky = VIAtmosphere::SKY_1;
    profiles[7].density = 1.0f;
    profiles[7].weather = (VIAtmosphere::WXTYPE)2;
    profiles[7].lavastorm = 0.0f;

    profiles[8].nearClip = 250.0f;
    profiles[8].farClip = 800.0f;
    profiles[8].color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    profiles[8].sky = VIAtmosphere::SKY_1;
    profiles[8].density = 1.0f;
    profiles[8].weather = (VIAtmosphere::WXTYPE)1;
    profiles[8].lavastorm = 0.0f;

    profiles[9].nearClip = 0.0f;
    profiles[9].farClip = 400.0f;
    profiles[9].color = VIColor32(210, 230, 180);
    profiles[9].sky = VIAtmosphere::SKY_1;
    profiles[9].density = 1.0f;
    profiles[9].weather = (VIAtmosphere::WXTYPE)1;
    profiles[9].lavastorm = 0.0f;

    profiles[10].nearClip = 250.0f;
    profiles[10].farClip = 800.0f;
    profiles[10].color = VIColor32(227, 247, 247);
    profiles[10].sky = VIAtmosphere::SKY_0;
    profiles[10].density = 1.0f;
    profiles[10].weather = (VIAtmosphere::WXTYPE)1;
    profiles[10].lavastorm = 0.0f;

    profiles[11].nearClip = 250.0f;
    profiles[11].farClip = 800.0f;
    profiles[11].color = VIColor32(233, 218, 166);
    profiles[11].sky = VIAtmosphere::SKY_0;
    profiles[11].density = 1.0f;
    profiles[11].weather = (VIAtmosphere::WXTYPE)1;
    profiles[11].lavastorm = 0.0f;

    profiles[12].nearClip = 150.0f;
    profiles[12].farClip = 800.0f;
    profiles[12].color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    profiles[12].sky = VIAtmosphere::SKY_2;
    profiles[12].density = 0.5f;
    profiles[12].weather = (VIAtmosphere::WXTYPE)1;
    profiles[12].lavastorm = 0.0f;

    profiles[13].nearClip = 0.0f;
    profiles[13].farClip = 400.0f;
    profiles[13].color = VIColor32(90, 140, 65);
    profiles[13].sky = VIAtmosphere::SKY_0;
    profiles[13].density = 1.0f;
    profiles[13].weather = (VIAtmosphere::WXTYPE)1;
    profiles[13].lavastorm = 0.0f;

    profiles[14].nearClip = 0.0f;
    profiles[14].farClip = 350.0f;
    profiles[14].color = VIColor32(140, 170, 120);
    profiles[14].sky = VIAtmosphere::SKY_2;
    profiles[14].density = 0.5f;
    profiles[14].weather = (VIAtmosphere::WXTYPE)1;
    profiles[14].lavastorm = 0.0f;

    profiles[15].nearClip = 250.0f;
    profiles[15].farClip = 800.0f;
    profiles[15].color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    profiles[15].sky = VIAtmosphere::SKY_1;
    profiles[15].density = 1.0f;
    profiles[15].weather = (VIAtmosphere::WXTYPE)8;
    profiles[15].lavastorm = 0.0f;

    profiles[16].nearClip = 250.0f;
    profiles[16].farClip = 800.0f;
    profiles[16].color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    profiles[16].sky = VIAtmosphere::SKY_1;
    profiles[16].density = 1.0f;
    profiles[16].weather = (VIAtmosphere::WXTYPE)1;
    profiles[16].lavastorm = 0.0f;

    profiles[17].nearClip = 0.0f;
    profiles[17].farClip = 800.0f;
    profiles[17].color = VIColor32(255, 170, 170);
    profiles[17].sky = VIAtmosphere::SKY_0;
    profiles[17].density = 1.0f;
    profiles[17].weather = (VIAtmosphere::WXTYPE)3;
    profiles[17].lavastorm = 0.0f;

    profiles[18].nearClip = 0.0f;
    profiles[18].farClip = 550.0f;
    profiles[18].color = VIColor32(110, 140, 30);
    profiles[18].sky = VIAtmosphere::SKY_1;
    profiles[18].density = 1.0f;
    profiles[18].weather = (VIAtmosphere::WXTYPE)8;
    profiles[18].lavastorm = 0.0f;

    profiles[19].nearClip = 0.0f;
    profiles[19].farClip = 600.0f;
    profiles[19].color = VIColor32(255, 170, 170);
    profiles[19].sky = VIAtmosphere::SKY_2;
    profiles[19].density = 1.0f;
    profiles[19].weather = (VIAtmosphere::WXTYPE)8;
    profiles[19].lavastorm = 1.0f;

    profiles[20].nearClip = 250.0f;
    profiles[20].farClip = 800.0f;
    profiles[20].color = VIColor32(175, 200, 240);
    profiles[20].sky = VIAtmosphere::SKY_1;
    profiles[20].density = 1.0f;
    profiles[20].weather = (VIAtmosphere::WXTYPE)6;
    profiles[20].lavastorm = 0.0f;

    profiles[21].nearClip = 0.0f;
    profiles[21].farClip = 600.0f;
    profiles[21].color = VIColor32(140, 170, 160);
    profiles[21].sky = VIAtmosphere::SKY_1;
    profiles[21].density = 1.0f;
    profiles[21].weather = (VIAtmosphere::WXTYPE)7;
    profiles[21].lavastorm = 0.0f;

    return 0;
}
