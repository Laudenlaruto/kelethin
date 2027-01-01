// build/port/datatest <SLUS_205.65>: reads the game's data, turns it back into the PS2's form and compares every byte. Then the same with a mistake in it.
#include "data.h"

#include <cstdio>

// items.cpp: the same tables as the game's own code sees them
extern "C" {
int countItems(int named, int *odd);
void changeItem(int what);          // 0 the price, 1 the name of another item, 2 a name from its second letter on, 3 as it was
}

int main(int argc, char **argv)
{
    if (argc < 2 || !data::load(argv[1])) {
        for (auto &p : data::problems)
            printf("  %s\n", p.c_str());
        printf("%d problems\n", int(data::problems.size()));
        return 1;
    }
    data::Result r = data::check();
    for (auto &p : data::problems)
        printf("  %s\n", p.c_str());
    printf("%d tables, %ld bytes, %d elements, %d pointers, %d strings; functions still without code: %d; tables that differ: %d\n", r.tables, r.bytes, r.elements, r.pointers, r.strings,
           data::functionsWithoutCode, r.different);

    // the game's own declaration of an item must find sensible things in the same memory
    int wrong = 0, items = countItems(0, &wrong), named = countItems(1, &wrong);
    printf("items %d, named items %d, odd ones %d\n", items, named, wrong);

    // mistakes that the comparison must notice
    int caught = 0;
    for (int what = 0; what < 3; what++) {
        changeItem(what);
        caught += data::check().different == r.different + 1;
        changeItem(3);
    }
    caught += data::check().different == r.different;
    printf("mistakes made on purpose: %s\n", caught == 4 ? "all noticed" : "NOT NOTICED");
    return r.different || wrong || !items || !named || caught != 4;
}
