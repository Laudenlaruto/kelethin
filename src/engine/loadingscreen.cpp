// The loading screen, in four pictures.

extern "C" int rand();
void VIDisplayScreen16(const char *name, int index, bool now);

extern int s_index __asm__("s_index.220");

void VIDisplayLoadingScreen(bool next)
{
    if (!next)
        s_index = rand() & 3;
    else
        s_index = (s_index + 1) % 4;
    VIDisplayScreen16("LOADING", s_index, next == false);
}
