// VITimeOfDay: the date and the time of the console as text.
#ifndef VITIMEOFDAY_H
#define VITIMEOFDAY_H

class VITimeOfDay {
public:
    static const char *GetMonth(int month);
    static const char *GetDayOfWeek(int month, int day, int year);
    static void GetDayOfWeek(int month, int day, int year, int &result);
    static int GetLocalTime(char *text, int size);
    static int GetLocalTime(unsigned short *text, int size);
};

#endif
