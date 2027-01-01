// The numbers that go into the functions of same_game.cpp and come out of them.
#pragma once

struct In {
    float f[64];
    double d[16];
    int i[16];
    long l[16];
};

struct Out {
    float f[80];
    double d[16];
    long i[64];
};

// how wild the numbers may be that a function gets
enum Wild { TAME, WIDE, FINITE, ANY };          // as in the game; of any size; any bits that are a number; any bits at all

struct Test {
    const char *name;
    void (*run)(const In &in, Out &out);
    Wild most;
};

extern Test gameTests[];
