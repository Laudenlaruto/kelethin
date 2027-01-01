// The story menu (story.h), on the game's side
#include "../../src/main/gameobject.h"
#include "../../src/main/net.h"
#include "../../src/main/script.h"
#include "character.h"
#include "story.h"

extern "C" int snprintf(char *, __SIZE_TYPE__, const char *, ...);
extern "C" int sscanf(const char *, const char *, ...);
extern int nmPlayersAlive;
void removeQuestFromLog(char *name);
void engineRemoveTask(void (*task)());

namespace {
struct Event {
    const char *name, *about;
    const char *variables;      // all are 1 when it is done, where nothing else stands behind them; the last one tells whether it is
    const char *quests;         // leave the log with it: the keys of their names
};
// Nothing here may take the way out of a place, which some of its scenes open: then =0 lets the scene play, or the text says it
const Event story[5][12] = {
    {{"Goblins in Kelethin", "The goblins are defeated, and the elevator is free.", "ke_talkedtoguard ke_goblinquestdone", "vanquish9a8e"},
     {"Ring in the goblin tunnels", "The way from Lesser to Greater Faydark is free. You do not get the ring.", "we_firstcut we_gotarmor", "upgrade2502"},
     {"Gates of the Faydark Ruins", "The gates in Greater Faydark are open.", "tgs we_gateshut oc_openedgates", "openthe46dd"},
     {"Elgoain", "The wounded Wood Elf in the Orc Cave is saved.", "oc_talkedtodyingelf oc_savedwoodelf", "saveelg42f4"},
     {"Catapults", "All ten catapults in the Faydark Ruins are destroyed.", "we_metothel we_firedcats we_halfcat newcatcount=10 we_ran we_lastcat", "destroy40e"},
     {"Black Scroll", "The commander in the Faydark Ruins has the scroll, and lets you go on to the orc camp.", "we_metcommander we_isaid we_delivered we_returnedscroll", "retrieve41ff"},
     {"Orc shaman", "The shaman in the Faydark Ruins is dead.", "shablockgone gate2open we_checkedorcs", "killorca27f"},
     {"Scout in the Forest Ruins", "You met him, and the door to the spiders is open.", "we_findunderworld sawleader1 we_openedpel we_creapt we_metscout", ""},
     {"Spider queen", "The ladder behind her is free, without a fight. The scout still has to lead you to her door.", "we_deadqueen", ""}},
    {{"Ant queen", "She is dead, and no ants are left in Blackdelve Reach.", "sawghubopen g_metbuilder g_killedantqueen", "killgiaf51d"},
     {"Lava pump", "It is repaired.", "g_metass wontractor g_repairedgenerator", "helpkole9ea fixpump7a41"},
     {"Tenya\u2019s kittens", "All five are back, and Tenya goes home.", "g_mettenya g_foukit0 g_foukit1 g_foukit2 g_foukit3 g_foukit4 kitten0 kitten1 kitten2 kitten3 kitten4 newkitcount=5 g_returneddaughter", "returntc76"},
     {"Reward of the nobleman", "He thanked you. You do not get his ruby, which pays for the boat: set the boat, too.", "g_talkedtonoble g_gotgold g_finishednoble", "returnn8e42"},
     {"Boat", "It is paid and ready.", "g_noboat g_gotboat", "obtainr1eed"},
     {"Army of the undead", "You need not fight it in the Caverns of the Fallen. It still stands there and the bridge stays up: enter the castle from Blackdelve Reach, or warp.", "s_seenfiriona s_armycome s_deadarmydead s_returndead s_killedhorsemen", "unlockt1584"},
     {"Lord Vanarhost", "He is dead, and you found the way out of the dungeons. You do not get the key of Babik\u2019s cell: set Babik at the boat, too.", "g_gotdropped sawnass g_opendung g_killedvanarhost", ""},
     {"Babik at the boat", "He is out of his cell, and reached the pier in Blackdelve Reach alive.", "g_sawnavcut g_openedcell g_noswoop g_rightway nav_hit_points=10 g_exitnav g_broughtnavigator", "getcellcc72 protect2a40"},
     {"Sylea and the bloodvine", "She has the plant, and left the castle. Babik shows himself only to who carries the plant: fetch it before you open his cell, or set Babik at the boat, too.", "g_gotbloodvine g_metsylea g_sawmeeting", "findbloe4ff"}},
    {{"Davel", "You talked to him in Water\u2019s Edge, and know of the horn.", "bh_truedavel=0 bh_sawbeachintro bh_talkedtodavel", ""},
     {"Slavers and Babik", "The slavers on the Western Island are dead, and Babik is free. You do not get his key, which frees Lazlo: set Lazlo, too.", "is_spokentobabik is_babiktriggered is_onslaverquest=0 is_islandclean is_cave2clean is_cave4clean is_seencave2clean is_seencave4clean is_seenislandclean is_killedallslavers is_babikhome", "killthe4646"},
     {"Rondo", "He is saved from the Dark Elves.", "is_gotwarned is_savedrondo is_rondohome", "explore451d"},
     {"Blessing of Kerriel", "With it you can walk into the sea at Bronzeholt.", "ki_metkerriel ki_gotblessing", "findacd51d"},
     {"Seal of the temple", "The fires count as out, and the way to Mormaz is open. The doors inside the Sealed Temple stay shut: warp to the Ashen Plain.", "mt_metmormaz st_seenentertemple st_unlockedtemple", "extinguief41"},
     {"Mormaz", "He is dead, and his portal works.", "mt_lockedmormaz mt_messagemormaz mt_fightingmormaz=0 mt_killedmormaz", ""},
     {"Lazlo in the Tower of Clouds", "He is free, and the gate there is open.", "ct_seengiantcut ct_killedgiant ct_talkedtolazlo ct_lazloatportal ct_seenlaztcut ct_freedlazlo", "findlazecc2"},
     {"Lazlo\u2019s raft", "It is built at Bronzeholt, and Lazlo is home.", "fs_sawfrozeintro fs_onraftquest=0 fs_fullraft fs_lazlohome bh_builtraft", "makearf9f3"}},
    {{"Trinkets for Gol", "He has all seven. You do not get his Shard of Hate: set the gate to the gardens, too.", "eh_talkedtogol eh_accepteddeal eh_trinketcounter=7 eh_beenbacktogol eh_finishedgolquest", "gathertc95"},
     {"Beast of the Arena", "It is dead. You do not get its Shard of Hate: set the gate to the gardens, too.", "eh_seendoors ar_seenentrance ar_seenorcs ar_seenpelys eh_killedbeast", ""},
     {"Gate to the Hanging Gardens", "It is open, without the two shards.", "eh_opendhate", ""}},
    {{"Minion of Hate", "The guard in the Plane of Hate is dead.", "hp_seenintro=0 hp_doorcheck hp_sawminion hp_miniondead", ""},
     {"Souls and the barrier", "The souls reached the Plane of Air, and Innoruuk\u2019s barrier falls when you get there.", "hp_sawhate4intro ap_spokentonat hp_onsoulquest hp_beentohate4 hp_unlockairdoor ap_barrierscene ap_freedsouls=6 ap_freedallsouls", "destroyc547"},
     {"Seal in Innoruuk\u2019s Lair", "It is broken, and Firiona is free.", "hp_talkedtofiriona hp_savedfir=0 hp_sealcounter=5 hp_sealbroken", ""},
     {"Blessing of Planar Steel", "With it you can hurt Innoruuk.", "ap_talkedtofiriona ap_gotweapon", ""}},
};
int events(int act) { int n = 0; while (n < 12 && story[act][n].name) n++; return n; }

// Without scriptGetGameState(), which adds a name that it does not find
int valueOf(const char *name)
{
    int value = 0;
    for (int i = 0; const char *e = scriptGameStateEntry(i, &value); i++)
        if (!strcmp(e, name))
            return value;
    return 0;
}
// The next of the variables of a list, and what it is when everything is done
bool next(const char *&list, char (&name)[32], int *done)
{
    int n = 0;
    *done = 1, name[0] = 0;
    if (sscanf(list, " %31[^ =]%n", name, &n) != 1)
        return false;
    list += n;
    if (sscanf(list, "=%d%n", done, &n) == 1)
        list += n;
    return true;
}
bool isDone(const Event &e)
{
    const char *last = strrchr(e.variables, ' ');
    return valueOf(last ? last + 1 : e.variables) != 0;
}
void set(const Event &e, bool done)
{
    char name[32];
    int value;
    for (const char *at = e.variables; next(at, name, &value);)
        scriptSetGameState(name, done ? value : 0);
    for (const char *at = e.quests; done && next(at, name, &value);)
        removeQuestFromLog(name);
}
int doneOf(int act)
{
    int n = 0;
    for (int i = 0; i < events(act); i++)
        n += isDone(story[act][i]);
    return n;
}

struct { int act, row; bool done; } waiting[16];
int waitingCount = 0;
void step()
{
    engineRemoveTask(step);
    for (int i = 0; i < waitingCount && gameIsFree(); i++)
        for (int k = 0; k < events(waiting[i].act); k++)
            if (!waiting[i].row || waiting[i].row == k + 1)
                set(story[waiting[i].act][k], waiting[i].done);
    waitingCount = 0;
}
}

int storyRows(int act, CharacterRow *rows, int most)
{
    if (!gameIsFree() || !nmPlayersAlive || act >= 5)
        return 0;
    const int all = events(act), done = doneOf(act);
    memset(rows, 0, sizeof *rows * most);
    for (int n = 0; n <= all && n < most; n++) {
        const Event *e = n ? &story[act][n - 1] : 0;
        strcpy(rows[n].name, e ? e->name : "The whole act");
        strcpy(rows[n].value, e ? (isDone(*e) ? "Done" : "Not yet") : done == all ? "Done" : done ? "In part" : "Not yet");
        snprintf(rows[n].about, sizeof rows[n].about, "%s%s It counts when you enter a place the next time. Nothing is kept until you save.", e ? "Done means: " : "",
                 e ? e->about : "Everything below at once. What you get for it in the story, you do not get here. To go on with the next act, warp there.");
    }
    return all + 1;
}

void storyChange(int act, int row)
{
    if (act >= 5 || row > events(act) || waitingCount >= 16)
        return;
    waiting[waitingCount].act = act, waiting[waitingCount].row = row;
    waiting[waitingCount++].done = row ? !isDone(story[act][row - 1]) : doneOf(act) < events(act);
    engineAddTask(step, 0x32, (char *)"story", 1);
}
