// VITimeOfDay: the names of the months and of the days, and which day a date is.
#include "vitimeofday.h"

const char *VITimeOfDay::GetMonth(int month)
{
    switch (month) {
    case 1:
        return "Jan";
    case 2:
        return "Feb";
    case 3:
        return "Mar";
    case 4:
        return "Apr";
    case 5:
        return "May";
    case 6:
        return "Jun";
    case 7:
        return "Jul";
    case 8:
        return "Aug";
    case 9:
        return "Sep";
    case 10:
        return "Oct";
    case 11:
        return "Nov";
    case 12:
        return "Dec";
    }
    return "???";
}

const char *VITimeOfDay::GetDayOfWeek(int month, int day, int year)
{
    int result;
    GetDayOfWeek(month, day, year + 2000, result);
    switch (result) {
    case 0:
        return "Mon";
    case 1:
        return "Tue";
    case 2:
        return "Wed";
    case 3:
        return "Thu";
    case 4:
        return "Fri";
    case 5:
        return "Sat";
    case 6:
        return "Sun";
    }
    return "???";
}

void VITimeOfDay::GetDayOfWeek(int month, int day, int year, int &result)
{
    int leap = 0;
    if (year % 4 == 0) {
        if (year % 100 == 0) {
            if (year % 400 == 0)
                leap = 1;
        } else {
            leap = 1;
        }
    }
    int rest = year % 100;
    result = rest + rest / 4;
    switch (month) {
    case 1:
        result += 6;
        break;
    case 2:
        result += 2;
        break;
    case 3:
        result += 2;
        break;
    case 4:
        result += 5;
        break;
    case 5:
        break;
    case 6:
        result += 3;
        break;
    case 7:
        result += 5;
        break;
    case 8:
        result += 1;
        break;
    case 9:
        result += 4;
        break;
    case 10:
        result += 6;
        break;
    case 11:
        result += 2;
        break;
    case 12:
        result += 4;
        break;
    }
    result += day;
    if (year < 2000)
        result += 1;
    if (leap && (month == 0 || month == 1))
        result -= 1;
    result %= 7;
    if (result <= 0)
        result += 7;
    result -= 1;
}
