// VIWndMessage::PromptText.
#include "viwndmessage.h"

const unsigned short *VIWndMessage::PromptText(const unsigned short *text, int quit)
{
    if (quit) {
        VIString::str8to16(promptText, 0x80, "|q");
    } else {
        promptText[0] = 0;
    }
    VIString::strcat16(promptText, 0x80, text);
    if (quit) {
        VIString::strcat16(promptText, 0x80, "|w");
    }
    return promptText;
}
