// What the user types into the registration pages: checks of names, addresses and dates.

extern "C" {
__SIZE_TYPE__ strlen(const char *s);
int sprintf(char *text, const char *format, ...);
}

bool IsValidUsernameOrPassword(const char *text)
{
    for (; *text; text++) {
        char c = *text;
        bool valid;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')
            valid = true;
        else
            valid = false;
        if (!valid)
            return false;
    }
    return true;
}

bool IsOtherEmailChar(char c)
{
    if (c == '$' || c == '"' || c == '<' || c == '>' || c == '(' || c == ')' || c == ';' || c == '-')
        return false;
    return true;
}

bool ValidateZipCode(const char *text)
{
    if (!text)
        return false;
    if (strlen(text) != 5)
        return false;
    for (; *text; text++) {
        char c = *text;
        if (c < '0' || c > '9')
            return false;
    }
    return true;
}

extern char sDayText[] __asm__("buf.3444");     // MakeDay()'s static buffer

// Two digits.
const char *MakeDay(const char *day)
{
    if (day[1])
        return day;
    sprintf(sDayText, "0%c", day[0]);
    return sDayText;
}
