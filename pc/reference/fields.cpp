#include "fields.h"

#include <cstring>
#include <fstream>
#include <sstream>

bool Fields::load(const char *file)
{
    std::ifstream f(file);
    std::vector<Member> *members = nullptr;
    for (std::string s; std::getline(f, s);) {
        std::istringstream words(s);
        if (s.rfind("class ", 0) == 0) {
            std::string word, name;
            words >> word >> name;
            members = &classes[std::to_string(name.size()) + name];
        } else if (members) {
            Member m;
            words >> m.ps2 >> m.here >> m.size >> m.kind >> m.name;
            members->push_back(m);
        }
    }
    return !classes.empty();
}

bool Fields::compare(const std::string &type, const void *here, EE &ee, uint32_t there, const std::function<void(const std::string &)> &tell) const
{
    auto c = classes.find(type);
    if (c == classes.end())
        return false;
    int attribute = 0;
    for (const Member &m : c->second) {
        // What the original leaves as it lay in memory: gaps ("pad.."), and of an item's attributes the values that its type does not use (with type -1 all of them)
        const size_t dot = m.name.rfind('.');
        const std::string last = dot == std::string::npos ? m.name : m.name.substr(dot + 1);
        if (last.rfind("pad", 0) == 0)
            continue;
        if (m.name.find("attributes[") != std::string::npos) {
            if (last == "type")
                attribute = ee.at<short>(there + uint32_t(m.ps2));
            else if (last != "value" || attribute == -1)
                continue;
        }
        // Lights flicker with the address of what they belong to (torch.cpp)
        if ((type == "7Lantern" || type == "5Torch" || type == "6Candle" || type == "4Lamp") && (m.name == "light.radius" || m.name == "light.intensity" || m.name == "light.worldRadius" ||
            m.name == "light.worldDirZ" || m.name == "light.x" || m.name == "light.y" || m.name == "light.z"))
            continue;
        const unsigned char *a = (const unsigned char *)here + m.here, *b = &ee.at<unsigned char>(there + uint32_t(m.ps2));
        char t[200];
        count++;
        if (m.kind == 'n') {
            if (!memcmp(a, b, size_t(m.size)))
                continue;
            int at = 0;
            while (a[at] == b[at])
                at++;
            const int unit = m.size >= 4 ? 4 : m.size, k = at / unit * unit;
            uint32_t x = 0, y = 0;
            memcpy(&x, a + k, size_t(unit)), memcpy(&y, b + k, size_t(unit));
            float p, q;
            memcpy(&p, &x, 4), memcpy(&q, &y, 4);
            snprintf(t, sizeof t, "%s+%d: %08x (%g), the PS2 %08x (%g)", m.name.c_str(), k, x, double(p), y, double(q));
        } else if (m.kind == 'b') {
            int32_t y;
            memcpy(&y, b, 4);
            if ((*a != 0) == (y != 0))
                continue;
            snprintf(t, sizeof t, "%s: %d, the PS2 %d", m.name.c_str(), *a, y);
        } else {
            uint64_t x = 0;
            uint32_t y;
            memcpy(&x, a, size_t(m.size)), memcpy(&y, b, 4);
            if ((x != 0) == (y != 0))
                continue;
            snprintf(t, sizeof t, "%s: address %s, the PS2 %#x", m.name.c_str(), x ? "set" : "0", y);
        }
        tell(t);
    }
    return true;
}
