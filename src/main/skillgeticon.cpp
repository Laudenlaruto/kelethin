// The Skill getIcon overrides (main/GameObject_3): each looks up its texture in icons.lmp.
// The lump and texture names are the retail rodata strings.
#include "skill.h"

void *lumpFindResource(char *lump, char *tex);


#define ICON(C, A, B) \
    extern char D_##A[]; \
    extern char D_##B[]; \
    void *C::getIcon() { return lumpFindResource(D_##A, D_##B); }

ICON(SkillShock, 004778A8, 004778B8)
ICON(SkillGroundPound, 004779C0, 004779D0)
ICON(SkillCharge, 00477A80, 00477A90)
ICON(SkillDiseaseBolt, 00477B58, 00477B68)
ICON(SkillDiseaseTrail, 00477C38, 00477C48)
ICON(SkillDiseaseShield, 00477D08, 00477D18)
ICON(SkillDarkness, 00477DB8, 00477DC8)
ICON(SkillConvertEnemy, 00477E50, 00477E60)
ICON(SkillConvertUndead, 00477F00, 00477F10)
ICON(SkillCyclone, 00477FA8, 00477FB8)
ICON(SkillHarmTouch, 00478040, 00478050)
ICON(SkillFireStorm, 00478150, 00478160)
ICON(SkillFireArrow, 00478218, 00478228)
ICON(SkillColdArrow, 004782C8, 004782D8)
ICON(SkillPoisonArrow, 00478390, 004783A0)
ICON(SkillMultiFire, 00478458, 00478468)
ICON(SkillExplodeArrow, 00478540, 00478550)
ICON(SkillFireFlares, 00478698, 004786A8)
ICON(SkillBash, 00478780, 00478790)
ICON(SkillBlessed, 004787D8, 004787E8)
ICON(SkillMinorHealing, 00478868, 00478878)
ICON(SkillAncestralCall, 004789B8, 004789C8)
ICON(SkillSummonSkeleton, 00478AD0, 00478AE0)
ICON(SkillLightningWeapons, 00478B98, 00478BA8)
ICON(SkillFireWeapons, 00478C48, 00478C58)
ICON(SkillColdWeapons, 00478CF8, 00478D08)
ICON(SkillRoot, 00478D68, 00478D78)
ICON(SkillCriticalHit, 00478DE0, 00478DF0)
ICON(SkillHolyShield, 00478E90, 00478EA0)
ICON(SkillHealing, 00478F60, 00478F70)
ICON(SkillConeOfFrost, 00478FF0, 00479000)
ICON(SkillUndeadShield, 004790A8, 004790B8)
ICON(SkillHolyStrike, 00479168, 00479178)
ICON(SkillShockOfFire, 004791E0, 004791F0)
ICON(SkillFrostStorm, 00479260, 00479270)
ICON(SkillHammerOfWrath, 00479440, 00479450)
ICON(SkillConeOfFire, 00479508, 00479518)
ICON(SkillWizardBeam, 00479630, 00479640)
ICON(SkillBlindingLight, 004796E0, 004796F0)
ICON(SkillRepulseUndead, 00479760, 00479770)
ICON(SkillDismissUndead, 00479840, 00479850)
ICON(SkillShockOfFrost, 00479948, 00479958)
ICON(SkillLifeTap, 00479998, 004799A8)
ICON(SkillClericRoot, 00479AA8, 00479AB8)
ICON(SkillEntangle, 00479B10, 00479B20)
ICON(SkillRangerCriticalHit, 00479BC8, 00479BD8)
ICON(SkillShieldBash, 00479C80, 00479C90)
