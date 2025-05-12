#include "character_factory.h"
#include "../core/game_state.h"
#include <dirent.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Maximum plugins supported
#define MAX_PLUGINS 32

// Plugin descriptor
typedef struct {
    int id;
    char name[64];
    void (*setupCharacter)(player* p, int characterId);
} CharacterPlugin;

static CharacterPlugin plugins[MAX_PLUGINS];
static int pluginCount = 0;

// Discover and load character plugins from ./characters/plugins
void initializeCharacterFactory(void) {
    const char* pluginDir = "./characters/plugins";
    DIR* dir = opendir(pluginDir);
    if (!dir) {
        perror("Failed to open plugin directory");
        return;
    }
    struct dirent* entry;
    while ((entry = readdir(dir)) && pluginCount < MAX_PLUGINS) {
        if (strstr(entry->d_name, ".so")) {
            char path[256];
            snprintf(path, sizeof(path), "%s/%s", pluginDir, entry->d_name);
            void* handle = dlopen(path, RTLD_NOW);
            if (!handle) continue;
            // Each plugin should expose registerCharacter(CharacterPlugin*)
            void (*registerFunc)(CharacterPlugin*) = dlsym(handle, "registerCharacter");
            if (registerFunc) {
                registerFunc(&plugins[pluginCount]);
                pluginCount++;
            } else {
                dlclose(handle);
            }
        }
    }
    closedir(dir);
}

// Create a new player instance for given character ID
player* createCharacterInstance(int characterId) {
    for (int i = 0; i < pluginCount; ++i) {
        if (plugins[i].id == characterId) {
            player* p = malloc(sizeof(player));
            memset(p, 0, sizeof(player));
            plugins[i].setupCharacter(p, characterId);
            return p;
        }
    }
    return NULL;
}