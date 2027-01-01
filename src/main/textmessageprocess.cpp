// textMessageProcess (unit main/keyboardGetNextKey), on its own: it reads the chat keys and edits the outgoing message.
#include "keyboard.h"

extern char netNetworkMode;
extern int chatOn;
extern int frontEndRunning;
signed char netGetLocalPlayerNmSafe(int n);
void textSend();
extern "C" void *memmove(void *dst, const void *src, __SIZE_TYPE__ n);

// In a message `type` counts its characters with the cursor, and b01 is where the cursor stands.

// Takes out the character before the cursor.
inline void textBackspace(msg &m)
{
    if (m.b01 != 0) {
        memmove(&m.data[m.b01 - 1], &m.data[m.b01], m.type - m.b01 + 1);
        m.b01--;
        m.type--;
    }
}

// Takes out the one behind it.
inline void textDelete(msg &m)
{
    if (m.b01 != m.type - 1) {
        memmove(&m.data[m.b01], &m.data[m.b01 + 1], m.type - m.b01);
        m.type--;
    }
}

// Puts a character in where the cursor is, as long as there is room.
inline void textInsert(msg &m, unsigned short c)
{
    if (m.type >= 0x7A)
        return;
    memmove(&m.data[m.b01 + 1], &m.data[m.b01], m.type - m.b01 + 1);
    outMsg.data[outMsg.b01++] = c;
    outMsg.type++;
}

// Without a network game or chat the keys are thrown away; otherwise the received messages age, and the typed keys edit the outgoing one: backspace, enter
// (sends it), the cursor keys, delete.
void textMessageProcess()
{
    if (netNetworkMode == 0 || chatOn == 0) {
        while (keyboardGetNextKey() != -1) {
        }
        return;
    }
    if (frontEndRunning != 0)
        return;
    outMsg.b02 = netGetLocalPlayerNmSafe(0);
    for (int i = 0; i < 8; i++) {
        if (inMsg[i].b02 != -2)
            msgTimeout[i]++;
    }
    if (waiting != 0)
        return;
    int key;
    while ((key = keyboardGetNextTranslatedKey()) != -1) {
        if (key == 8) {
            textBackspace(outMsg);
        } else if (key == 13) {
            if (outMsg.b02 != -1) {
                textSend();
                return;
            }
        } else if (key == 17) {
            if (outMsg.b01 != 0) {
                outMsg.data[outMsg.b01] = outMsg.data[outMsg.b01 - 1];
                outMsg.b01--;
            }
        } else if (key == 18) {
            if (outMsg.b01 != outMsg.type - 1) {
                outMsg.data[outMsg.b01] = outMsg.data[outMsg.b01 + 1];
                outMsg.b01++;
            }
        } else if (key == 26) {
            textDelete(outMsg);
        } else {
            textInsert(outMsg, key);
        }
    }
}
