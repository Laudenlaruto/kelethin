// The keyboard and the text chat built on it (unit main/keyboardGetNextKey).
#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "../engine/vikeyboard.h"

extern VIKeyboard vik;  // 0x8D86A0

// A chat message as sent over the network.
struct msg {
    unsigned char type;         // 0x00
    unsigned char b01;          // 0x01
    signed char b02;            // 0x02
    char data[0x7B];            // 0x03: data[0] is how many characters fit, then the text
};

extern msg outMsg;          // 0x8D88B8
extern msg inMsg[8];        // 0x8D8938: the last messages received, newest first
extern int msgTimeout[8];   // 0x8D8D28: per received message
extern int waiting;         // 0x486DAC
extern int dataHandle;      // 0x486DB0: the handle netRegisterMessageHandler gave textHandler

void *memcpy(void *dst, const void *src, __SIZE_TYPE__ n);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ n);

void textHandler(unsigned char *data, int size);
int netRegisterMessageHandler(void (*handler)(unsigned char *, int));

extern int inesc;  // 0x4865D4: an escape was seen; the next key is a command key
int keyboardGetNextKey();
int keyboardGetNextTranslatedKey();

void keyboardFree();
void keyboardRestart();
void initOutMsg();
void textInitNet();

#endif
