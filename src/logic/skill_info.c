#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "skill.h"

// Dynamic table pointers for JSON-loaded data
static SkillInfo* dynamicTable = NULL;
static int dynamicCount = 0;

// Initialize skill metadata from JSON config
static void initializeSkillInfo(void) {
    if (dynamicTable) return;
    FILE* f = fopen("assets/configs/skills.json", "r");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    rewind(f);
    char* text = malloc(len + 1);
    fread(text, 1, len, f);
    text[len] = '\0';
    fclose(f);
    // TODO: parse JSON in 'text' to populate dynamicTable and dynamicCount
    // For now, fallback to static skillTable
    dynamicTable = skillTable;
    dynamicCount = skillCount;
    free(text);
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