// What is left of the game's own online part (its login and matchmaking have no server any more, and the port does not have them): names that other code still mentions.
#include <cstdint>

#ifdef __APPLE__
#define NAMED(name) __asm__("_" name)
#else
#define NAMED(name) __asm__(name)
#endif

extern "C" {
alignas(16) char noAlphaFillMaterial[16] NAMED("_ZN11VIGUIObject19m_alphaFillMaterialE");
alignas(16) char noFreeLists[256] NAMED("_ZN24__default_alloc_templateILb0ELi0EE12_S_free_listE");
alignas(16) char noFocus[16] NAMED("_ZN5VIWnd6mFocusE");
alignas(16) char noRealmGateway[64] NAMED("_ZTIN12RealmService15RealmGatewayAPIE");
uint32_t sceLibnetHtonl(uint32_t n) { return __builtin_bswap32(n); }
}
