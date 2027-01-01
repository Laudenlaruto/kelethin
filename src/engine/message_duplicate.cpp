// srs/message: copies of messages, and where their list keys are.

#define uassert(expression) if (!(expression)) _uassert(#expression, "../drdp/message.cpp", __LINE__)
#include "drdptypes.h"

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
void _uassert(const char *expression, const char *filename, int lineno);
}

int message_duplicate(message_t **copy, message_t *message)
{
    *copy = 0;
    int result;
    message_t *duplicate = (message_t *)malloc(message->size + sizeof(message_t));
    if (!duplicate) {
        result = -2;
    } else {
        memcpy(duplicate, message, message->size + sizeof(message_t));
        result = 0;
        *copy = duplicate;
    }
    return result;
}

int message_get_key_offset(int index)
{
    int offset = -1;
    switch (index) {
    case 0:
        offset = MEMBER_OFFSET(message_t, seqnum);
        break;
    default:
#line 397
        uassert(!"unknown key index");
    }
    return offset;
}
