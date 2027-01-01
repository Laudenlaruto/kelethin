// AutoPropLP's constructor (main/AutoProp), on its own.
#include "autoprop.h"

extern "C" int sprintf(char *, const char *, ...);
int strticmp(const char *a, const char *b);
int hasLightOrParticleNumber(char **tags, int n);

// Builds up to four parts (AddParticle) from the tags, then reads for each part in which frames of each state its particles and
// its light are on: "Particle<part>" is a string of 0 and 1, one for each state, and "Particle<part>State<state>on" and "off" are
// the frames; -1 stands for always.
AutoPropLP::AutoPropLP(char *name, Point3 pos, short heading, char **res) : AutoProp(name, pos, heading, res)
{
    made[0] = 0;
    made[1] = 0;
    made[2] = 0;
    made[3] = 0;
    if (hasLightOrParticleNumber(res, 0))
        made[0] = new AddParticle(pos, tags, 0);
    if (hasLightOrParticleNumber(res, 1))
        made[1] = new AddParticle(pos, tags, 1);
    if (hasLightOrParticleNumber(res, 2))
        made[2] = new AddParticle(pos, tags, 2);
    if (hasLightOrParticleNumber(res, 3))
        made[3] = new AddParticle(pos, tags, 3);
    parts[0] = made[0];
    parts[1] = made[1];
    parts[2] = made[2];
    parts[3] = made[3];
    for (int i = 0; i < 4; i++) {
        char buf[64];
        char *s;
        int j;
        int pFlag = 0, lFlag = 0;
        tint[i] = 0;
        sprintf(buf, "Shadowballemitter%d", i);
        if (findTagString(buf, 0)) {
            drawFlags |= 1;
            tint[i] |= 1;
        }
        for (int k = 0; k < 10; k++) {
            particleWin[i][k].lo = -1;
            particleWin[i][k].hi = 0;
        }
        sprintf(buf, "Particle%d", i);
        s = findTagString(buf, 0);
        if (s) {
            pFlag = 1;
            char *p = s;
            for (j = 0; j < 10 && *p; j++, p++) {
                particleWin[i][j].lo = *p == '1' ? 0 : -1;
                particleWin[i][j].hi = *p == '1' ? -1 : 0;
            }
        }
        for (j = 0; j < 10; j++) {
            sprintf(buf, "Particle%dState%don", i, j);
            if (findTagInt(buf, 0)) {
                particleWin[i][j].lo = findTagInt(buf, 0);
                pFlag = 1;
                if (particleWin[i][j].hi == 0)
                    particleWin[i][j].hi = -1;
            }
            sprintf(buf, "Particle%dState%doff", i, j);
            if (findTagInt(buf, 0)) {
                pFlag = 1;
                if (particleWin[i][j].lo == -1)
                    particleWin[i][j].lo = 0;
                particleWin[i][j].hi = findTagInt(buf, 0);
            }
        }
        if (!pFlag)
            for (int k = 0; k < 10; k++) {
                particleWin[i][k].lo = 0;
                particleWin[i][k].hi = -1;
            }
        for (int k = 0; k < 10; k++) {
            lightWin[i][k].lo = -1;
            lightWin[i][k].hi = 0;
        }
        sprintf(buf, "Light%d", i);
        s = findTagString(buf, 0);
        if (s) {
            lFlag = 1;
            char *p = s;
            for (j = 0; j < 10 && *p; j++, p++) {
                lightWin[i][j].lo = *p == '1' ? 0 : -1;
                lightWin[i][j].hi = *p == '1' ? -1 : 0;
            }
        }
        for (j = 0; j < 10; j++) {
            sprintf(buf, "Light%dState%don", i, j);
            if (findTagInt(buf, 0)) {
                lightWin[i][j].lo = findTagInt(buf, 0);
                lFlag = 1;
                if (lightWin[i][j].hi == 0)
                    lightWin[i][j].hi = -1;
            }
            sprintf(buf, "Light%dState%doff", i, j);
            if (findTagInt(buf, 0)) {
                lFlag = 1;
                if (lightWin[i][j].lo == -1)
                    lightWin[i][j].lo = 0;
                lightWin[i][j].hi = findTagInt(buf, 0);
            }
        }
        if (!lFlag)
            for (int k = 0; k < 10; k++) {
                lightWin[i][k].lo = 0;
                lightWin[i][k].hi = -1;
            }
    }
    if (!strticmp(name, "lamp") || !strticmp(name, "antlight")) {
        if (made[0])
            made[0]->f17C = 30;
        if (made[1])
            made[1]->f17C = 30;
        if (made[2])
            made[2]->f17C = 30;
        if (made[3])
            made[3]->f17C = 30;
    }
}
