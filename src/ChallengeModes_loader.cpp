/*
 * Copyright (C) 2016+ AzerothCore <www.azerothcore.org>, released under GNU AGPL v3 license: https://github.com/azerothcore/azerothcore-wotlk/blob/master/LICENSE-AGPL3
 */

// From SC
void AddSC_mod_challenge_modes();
#if defined(NAXX_CHALLENGE_RAID_LIFETIME_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_LIFETIME_DIAGNOSTIC == 1
void AddSC_NaxxChallengeRaidLifetimeDiagnostic();
#endif

// Add all
// cf. the naming convention https://github.com/azerothcore/azerothcore-wotlk/blob/master/doc/changelog/master.md#how-to-upgrade-4
// additionally replace all '-' in the module folder name with '_' here
void Addmod_challenge_modesScripts()
{
    AddSC_mod_challenge_modes();
#if defined(NAXX_CHALLENGE_RAID_LIFETIME_DIAGNOSTIC) && NAXX_CHALLENGE_RAID_LIFETIME_DIAGNOSTIC == 1
    AddSC_NaxxChallengeRaidLifetimeDiagnostic();
#endif
}
