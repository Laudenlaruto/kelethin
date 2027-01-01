// showNetPlayerStatus (main/GameObject), on its own.
#define LAUNCHPEER_INFO         // LaunchPeer: all behind the first address is a part of its own
#include "net.h"
#include "netlobby.h"

// How many ints a peer takes: the counts of failures are looked up as one table, a row for each peer.
enum { PEER_INTS = sizeof(LaunchPeer) / sizeof(int) };

// Draws who takes part in a net game that starts: a card for each with name, level, gold and how far he is, and the buttons below.
void showNetPlayerStatus()
{
    int baseX;
    int ready = 0;
    if (hostStartedWithoutMe) {
        fontStart(smallFont, 6, 0x80425D5F, -1);
        fontPrintWrapCenteredu(320, 200, textGetString("netLaunchStartedWithoutMe"), 400, -100, 580, 21);
        fontEnd();
    } else if (netLaunchExpirationCount >= 0xA8D) {
        fontStart(smallFont, 6, 0x80425D5F, -1);
        fontPrintWrapCenteredu(320, 200, textGetString("netLaunchNoHost"), 400, -100, 580, 21);
        fontEnd();
    } else {
        static char *texStrings[10] = {
            "b_bm.tex", "b_bf.tex", "b_wem.tex", "b_wef.tex", "b_hem.tex",
            "b_hef.tex", "b_em.tex", "b_ef.tex", "b_dem.tex", "b_def.tex"};
        baseX = 0x153 - netGameLaunchInfo.numPeers * 74;
        for (int i = 0; i < netGameLaunchInfo.numPeers; i++) {
            char buf[0x80];
            unsigned short ubuf[128];
            LaunchPeer *peer = &launchPeers[i];
            int x = baseX + i * 148;
            fontStart(smallFont, 6, 0x80425D5F, -1);
            if (i == 0) {
                fontPrintCenteredu(x + 54, 0x46, textGetString("netLaunchHost"), 1000000);
            } else {
                usprintf(ubuf, textGetString("netLaunchOther"), (float)(i + 1), 0, 0, 0, 0, 0, 0, 0);
                fontPrintCenteredu(x + 54, 0x46, ubuf, 1000000);
            }
            fontEnd();
            textureDrawBorder(x, 100, 110, 108, 6, 0x80808080, 0, 1, 0);
            if (peer->info.state != 0 || netGameLaunchInfo.peerIndex == i) {
                _texture *tex = (_texture *)lumpFindResource("hud.lmp", texStrings[peer->info.texIndex]);
                textureDrawColor(tex, x + 4, 0x68, 6, 0x80808080);
                fontStart(smallFont, 6, 0x80808080, -1);
                sprintf(buf, peer->info.name);
                while ((int)strlen(buf) >= 12)
                    buf[strlen(buf) - 1] = 0;
                if (strlen(buf) != strlen(peer->info.name))
                    strcat(buf, "...");
                fontColor(0x80425D5F, -1, 0);
                fontPrintCentered(x + 54, 0xD3, buf, 10000);
                fontPrintCenteredu(x + 54, 0xF5, textGetString("netLaunchLevel"), 1000000);
                fontColor(0x80404040, -1, 0);
                sprintf(buf, "%d", peer->info.level);
                fontPrintCentered(x + 54, 0x106, buf, 10000);
                fontColor(0x80425D5F, -1, 0);
                fontPrintCenteredu(x + 54, 0x117, textGetString("netLaunchGold"), 1000000);
                fontColor(0x80404040, -1, 0);
                sprintf(buf, "%d", peer->info.gold);
                fontPrintCentered(x + 54, 0x128, buf, 10000);
                fontEnd();
            }
            fontStart(smallFont, 6, 0x80808080, -1);
            if (i == netGameLaunchInfo.peerIndex) {
                ustrcpy(ubuf, textGetString("netLaunchReady"));
                fontColor(0x80204020, -1, 0);
            } else {
                fontColor(0x800000FF, -1, 0);
                switch (launchPeers[i].info.state) {
                case 0:
                    ustrcpy(ubuf, textGetString("netLaunchContacting"));
                    fontColor(0x80202040, -1, 0);
                    break;
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                    usprintf(ubuf, textGetString("netLaunchTransfer"),
                             (float)peer->info.xferDone / (float)peer->info.xferTotal * 100.0f, 0, 0, 0, 0, 0, 0, 0);
                    fontColor(0x80004040, -1, 0);
                    break;
                case 7:
                case 8:
                    ustrcpy(ubuf, textGetString("netLaunchReady"));
                    fontColor(0x80204020, -1, 0);
                    if (netGameLaunchInfo.peerIndex == netGameLaunchInfo.hostIndex)
                        ready++;
                    break;
                case 9:
                    ustrcpy(ubuf, textGetString("netLaunchError"));
                    fontColor(0x800000C4, -1, 0);
                    break;
                }
            }
            fontPrintCenteredu(x + 54, 0x14A, ubuf, 1000000);
            if (MC_Debug && i != netGameLaunchInfo.peerIndex) {
                LaunchPeer *all = launchPeers;
                LaunchPeer::Info *info = &all->info;
                if (info->devFail[netGameLaunchInfo.peerIndex * PEER_INTS + i] || info->devFail[i * PEER_INTS + netGameLaunchInfo.peerIndex]) {
                    fontColor(0x80000060, -1, 0);
                    sprintf(buf, "dev fail=%d\n", info->devFail[netGameLaunchInfo.peerIndex * PEER_INTS + i]);
                    fontPrintCentered(x + 54, 0x15B, buf, 10000);
                }
            }
            fontEnd();
        }
    }
    if (netLaunchTimer) {
        usprintf(hudFooterUni, textGetString("netLaunchStarting"), (float)padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
    } else if (ready) {
        usprintf(hudFooterUni, textGetString("netLaunchHostPrompt"), (float)padAcceptButtonFontChar,
                 (float)padBackButtonFontChar, 0, 0, 0, 0, 0, 0);
    } else {
        usprintf(hudFooterUni, textGetString("MemcardBack"), (float)padBackButtonFontChar, 0, 0, 0, 0, 0, 0, 0);
    }
    hudShowMsg(textGetString("netLaunchTitle"), 0, hudFooterUni, 128, 0x260 - (4 - netGameLaunchInfo.numPeers) * 74, 0x11C);
}
