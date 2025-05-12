#include "skill_info.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Static fallback skill metadata table
static SkillInfo skillTable[] = {
    {100, CARD_ATTACK, 1},
    {101, CARD_ATTACK, 2},
    {102, CARD_ATTACK, 3},
    {200, CARD_DEFENSE, 1},
    {201, CARD_DEFENSE, 2},
    {202, CARD_DEFENSE, 3},
    {300, CARD_MOVEMENT, 1},
    {301, CARD_MOVEMENT, 2},
    {302, CARD_MOVEMENT, 3},
    {400, CARD_SKILL, 0}
};
static const int skillCount = sizeof(skillTable) / sizeof(SkillInfo);

// Dynamic table pointers for JSON-loaded data
static SkillInfo* dynamicTable = NULL;
static int dynamicCount = 0;

// Initialize skill metadata from JSON config
static void initializeSkillInfo(void) {
    if (dynamicTable) return;
    // Attempt to load from JSON (fallback to static table)
    // TODO: parse assets/configs/skills.json
    dynamicTable = skillTable;
    dynamicCount = skillCount;
}

SkillInfo getSkillInfo(int id) {
    initializeSkillInfo();
    for (int i = 0; i < dynamicCount; ++i) {
        if (dynamicTable[i].id == id) {
            return dynamicTable[i];
        }
    }
    // Default if not found
    SkillInfo info = { id, CARD_SKILL, 0 };
    return info;
}