// Unit main/menuRun: the debug menu (selection, colours, drawing).
#include "debugrecall.h"
#include "resource.h"
#include "creature.h"
#include "pad.h"

extern float t_004844E8;                // 0..1: how far the menu has faded in; it takes input once it is 1
extern int gameBailFromGameLoop;
extern int padAcceptButton;             // the button bit that accepts
extern struct pad pad[4];               // the variable hides the type name

static inline void menuSound(char *name)
{
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), 0, 1.0f);
}

// Runs the menu for a frame: it fades in, then the pad (the given one, or all four ORed) moves the selection over the lines that can be selected and
// changes the selected line's value (left/right on ints, floats, sliders and on/off lines, the accept button on on/off lines). Returns the selected
// line, and tells in *changed whether it moved.
int menuRun(Menu *menu, struct pad *p, int *changed)
{
    int n = 0;
    while (menu[n].name)
        n++;
    int pressed = 0;
    int held = 0;
    int selected = menu[n].color & 0x7F;
    int previous = menu[n].color >> 8;
    int old = selected;
    t_004844E8 += 0.202999f;
    if (t_004844E8 >= 1.0f)
        t_004844E8 = 1.0f;
    if (t_004844E8 >= 1.0f) {
        if (!p) {
            for (int i = 0; i < 4; i++) {
                pressed |= pad[i].repeat;
                held |= pad[i].buttons;
            }
        } else {
            pressed = p->repeat;
            held = p->buttons;
        }
        int dir = 0;
        if (pressed & 0x101000) {
            selected--;
            dir = -1;
        }
        if (pressed & 0x204000) {
            selected++;
            dir = 1;
        }
        if (selected < 0)
            selected = 0;
        if (selected > n - 1)
            selected = n - 1;
        while (dir && (menu[selected].color == 5 || (menu[selected].flags & 1))) {
            selected += dir;
            if (selected < 0) {
                selected = 0;
                break;
            }
            if (selected > n - 1) {
                selected = n - 1;
                break;
            }
        }
        if (menu[selected].color == 5 || (menu[selected].flags & 1)) {
            selected = old;
            if (menu[selected].color == 5 || (menu[selected].flags & 1))
                selected = 0;
        }
        if (selected != old && gameBailFromGameLoop != 0x65)
            menuSound("menu_main_toggle.anm");
        if (pressed & 0x408000) {
            switch (menu[selected].color) {
            case 0:
                break;
            case 1:
                (*menu[selected].value)--;
                menuSound("menu_main_toggle.anm");
                break;
            case 2:
                *(float *)menu[selected].value -= 0.1f;
                menuSound("menu_main_toggle.anm");
                break;
            case 3:
                *menu[selected].value = !*menu[selected].value;
                menuSound("menu_main_toggle.anm");
                break;
            }
        }
        if (held & 0x408000) {
            if (menu[selected].color == 4) {
                *(float *)menu[selected].value -= 0.008333333f;
                if (*(float *)menu[selected].value < 0.0f)
                    *(float *)menu[selected].value = 0.0f;
            }
        }
        if (held & 0x802000) {
            if (menu[selected].color == 4) {
                *(float *)menu[selected].value += 0.008333333f;
                if (*(float *)menu[selected].value > 1.0f)
                    *(float *)menu[selected].value = 1.0f;
            }
        }
        if (pressed & padAcceptButton) {
            if (menu[selected].color == 3) {
                *menu[selected].value = !*menu[selected].value;
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "menu_main_accept.anm"), 0, 1.0f);
            }
        }
        if (pressed & 0x802000) {
            switch (menu[selected].color) {
            case 0:
                break;
            case 1:
                (*menu[selected].value)++;
                menuSound("menu_main_toggle.anm");
                break;
            case 2:
                *(float *)menu[selected].value += 0.1f;
                menuSound("menu_main_toggle.anm");
                break;
            case 3:
                *menu[selected].value = !*menu[selected].value;
                menuSound("menu_main_toggle.anm");
                break;
            }
        }
        if (selected != old) {
            t_004844E8 = 0.0f;
            previous = old;
        }
        menu[n].color = selected | previous << 8;
    }
    if (changed)
        *changed = old != selected;
    return selected;
}

unsigned int lerpColor(unsigned int a, unsigned int b, float t)
{
    float ar = a & 0xFF;
    float ag = (a & 0xFF00) >> 8;
    float ab = (a & 0xFF0000) >> 16;
    float aa = (a & 0xFF000000) >> 24;
    float br = b & 0xFF;
    float bg = (b & 0xFF00) >> 8;
    float bb = (b & 0xFF0000) >> 16;
    float ba = (b & 0xFF000000) >> 24;
    return (unsigned int)(ar + (br - ar) * t)
           | ((unsigned int)(ag + (bg - ag) * t) << 8)
           | ((unsigned int)(ab + (bb - ab) * t) << 16)
           | ((unsigned int)(aa + (ba - aa) * t) << 24);
}

// Selects line `line` of the menu, clamped to its lines: the position is kept in the colour field of the terminating line
// (both bytes of the low half), where menuRun reads it.
void menuSetPos(Menu *menu, int line)
{
    int n = 0;
    while (menu[n].name)
        n++;
    int last = n - 1;
    if (line < 0)
        line = 0;
    if (line > last)
        line = last;
    menu[n].color = line | line << 8;
}
