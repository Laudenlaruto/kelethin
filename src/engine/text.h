// String: one pointer, as the online lobby's objects hold it. The lobby itself is not part of this program
// (its server is gone), so nothing ever puts a text in one; only the objects' sizes still count.
#pragma once

struct String {
    const char *data = nullptr;
};
