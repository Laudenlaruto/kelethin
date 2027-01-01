// srs/IsLetterOrNumber.

int ValidateCreditCardFormat(const char *number)
{
    if (!number)
        return 0;
    while (*number) {
        if ((unsigned)(*number - '0') >= 10)
            return 0;
        number++;
    }
    return 1;
}
