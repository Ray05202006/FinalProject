#include <ncurses.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "screen.h"
#include "tf/bot.h"
#include "view.h"

enum { MAX_VALUES = 600, END_TURN = 10 };

typedef struct {
    int character, level;          // -1 asks the player
    int enemy, partner;            // -1 picks a random character
    int teams, relics;             // -1 asks the player
    int custom_relics;             // -1 asks the player of a game with relics
    int delay;                     // milliseconds before each choice of the computer, -1 for the usual
    uint64_t seed;
    const char* log_path;
} options;

static const char* const LEVEL_NAMES[TF_BOT_LEVELS] = {"簡單", "普通", "困難"};
static const char* const CHARACTER_NOTES[TF_CHARACTER_COUNT] = {
    [TF_LITTLE_RED_HOOD] = "棄掉多餘的技能牌來增加傷害和射程，還能把手牌存到之後的回合。",
    [TF_SNOW_WHITE] = "把中毒牌塞進對手的牌庫，讓對手的抽牌越來越差。",
    [TF_SLEEPING_BEAUTY] = "受傷會累積覺醒 TOKEN，覺醒後花費 TOKEN 打出強力攻擊。",
    [TF_ALICE] = "每回合換一個身份：紅心皇后擅長攻擊，瘋帽子擅長防禦，柴郡貓擅長移動。",
    [TF_MULAN] = "累積氣，再用氣強化攻擊、移動和抽牌。",
    [TF_KAGUYA] = "把防禦轉成攻擊，在對手的回合反擊。",
    [TF_MERMAID] = "在場上布置觸手，從遠處攻擊並控制位置。",
    [TF_MATCH_GIRL] = "把火柴放進對手的牌庫，用能量和生命換取爆發力。",
    [TF_DOROTHY] = "接連使用越來越強的技能來累積連擊 TOKEN。",
    [TF_SCHEHERAZADE] = "把命運 TOKEN 放在供應牌庫上，讓對手的牌反過來傷害自己。",
};

static int ask_character(void) {
    static char details[TF_CHARACTER_COUNT][512];
    list_item items[TF_CHARACTER_COUNT];
    static game sample;
    for (int c = 0; c < TF_CHARACTER_COUNT; c++) {
        tf_new_game(&sample, &(tf_setup){.player_count = 2, .character = {(uint8_t)c, (uint8_t)c}});
        const player* p = &sample.players[0];
        snprintf(details[c], sizeof(details[c]), "%s\n\n生命 %d　防禦上限 %d　必殺閥值 %d", CHARACTER_NOTES[c],
                 p->max_life, p->max_defense, p->ultimate_gate);
        items[c] = (list_item){tf_character_name(c), details[c]};
    }
    return choose_from_list("選擇你的角色", "上下選擇  Enter 確定  q 離開", items, TF_CHARACTER_COUNT);
}

static bool ask_mode(options* chosen) {
    static const list_item MODES[] = {
        {"一對一", "你對一個電腦對手，場地 9 格。"},
        {"一對一（遺跡模式）", "場地每一格都有一張遺跡牌，可以棄技能牌來觸發。"},
        {"2v2", "你和電腦隊友對兩個電腦對手，兩條軌道，場地 11 格。"},
        {"2v2（遺跡模式）", "2v2，加上兩條軌道共用的遺跡牌。"},
    };
    int mode = choose_from_list("遊戲模式", "上下選擇  Enter 確定  q 離開", MODES, 4);
    chosen->teams = mode / 2;
    chosen->relics = mode % 2;
    return mode >= 0;
}

// Off comes first. While too few relics of the printed game are known, only a
// deck with our own can be played.
static int ask_custom_relics(int player_count) {
    static const list_item ITEMS[] = {
        {"不使用", "只有原版的遺跡牌。"},
        {"使用", "把自訂的遺跡牌和原版的洗在一起。名稱後面會標明「（自訂）」，場地上則是星號。"},
    };
    static const list_item ONLY_CUSTOM[] = {
        {"使用", "原版遺跡牌的資料還不夠，所以現在只能加入自訂的遺跡牌來玩。名稱後面會標明「（自訂）」，場地上則是星號。"},
    };
    static game sample;
    tf_setup setup = {.player_count = (uint8_t)player_count, .character = {0, 1, 2, 3}, .relics = true};
    bool original = tf_new_game(&sample, &setup);
    int answer = choose_from_list("自訂遺跡牌", "上下選擇  Enter 確定  q 離開", original ? ITEMS : ONLY_CUSTOM,
                                  original ? 2 : 1);
    return answer < 0 || original ? answer : 1;
}

static int ask_level(void) {
    static const char* const NOTES[TF_BOT_LEVELS] = {"照簡單的原則出牌。", "每個選擇都先試想一次結果。",
                                                      "每個選擇都多試想幾次結果。"};
    list_item items[TF_BOT_LEVELS];
    for (int i = 0; i < TF_BOT_LEVELS; i++) items[i] = (list_item){LEVEL_NAMES[i], NOTES[i]};
    return choose_from_list("電腦的強度", "上下選擇  Enter 確定  q 離開", items, TF_BOT_LEVELS);
}

static bool confirm_quit(void) {
    static const list_item ANSWERS[] = {{"繼續遊戲", ""}, {"離開", "這一局不會保存。"}};
    return choose_from_list("要離開嗎？", "上下選擇  Enter 確定", ANSWERS, 2) == 1;
}

// Ending the turn comes last, after everything that can still be done.
static int list_options(const game* g, int32_t* values) {
    int count = tf_legal_values(g, values, MAX_VALUES);
    if (tf_state(g) != TF_MENU) return count;
    for (int i = 0; i + 1 < count; i++) {
        if (values[i] != END_TURN) continue;
        values[i] = values[i + 1];
        values[i + 1] = END_TURN;
    }
    return count;
}

// Waits so that the choices of the computer can be followed. Any key goes on
// at once. Returns false when the player leaves.
static bool wait_for_computer(int delay) {
    timeout(delay);
    int key = getch();
    timeout(-1);
    return key != 'q' || !confirm_quit();
}

// Different characters for everyone who has none yet.
static void fill_table(const options* chosen, tf_setup* setup) {
    int wanted[TF_MAX_PLAYERS] = {chosen->character, chosen->enemy, chosen->partner, -1};
    uint32_t taken = 0;
    uint64_t dice = chosen->seed;
    setup->player_count = chosen->teams == 1 ? 4 : 2;
    for (int pid = 0; pid < setup->player_count; pid++)
        if (wanted[pid] >= 0) taken |= 1u << wanted[pid];
    for (int pid = 0; pid < setup->player_count; pid++) {
        for (; wanted[pid] < 0; dice = dice / 7 + 1) {
            int pick = (int)(dice % TF_CHARACTER_COUNT);
            while (taken & 1u << pick) pick = (pick + 1) % TF_CHARACTER_COUNT;
            taken |= 1u << pick;
            wanted[pid] = pick;
        }
        setup->character[pid] = (uint8_t)wanted[pid];
    }
}

// Lets the player at the keyboard decide. Returns false when they leave.
static bool ask_player(view* v, int32_t* choice) {
    v->selected = 0;
    while (true) {
        draw_game(v);
        switch (getch()) {
            case KEY_UP: v->selected = (v->selected + v->count - 1) % v->count; break;
            case KEY_DOWN: v->selected = (v->selected + 1) % v->count; break;
            case '\n':
            case KEY_ENTER:
            case ' ': *choice = v->values[v->selected]; return true;
            case 27:
                if (tf_state(v->g) != TF_MENU && tf_is_legal(v->g, 0)) {
                    *choice = 0;
                    return true;
                }
                break;
            case 'h': show_help(); break;
            case 'p': show_piles(v); break;
            case 'q':
                if (confirm_quit()) return false;
                break;
            case ERR: return false;  // the terminal is gone
            default: break;
        }
    }
}

static bool play(const options* chosen) {
    static game g;
    static journal log;
    static int32_t values[MAX_VALUES];
    if (chosen->log_path) log.file = fopen(chosen->log_path, "w");
    tf_listener listener = journal_listener(&log);
    tf_setup setup = {.relics = chosen->relics == 1,
                      .custom_relics = chosen->custom_relics == 1,
                      .seed = chosen->seed,
                      .listener = &listener};
    fill_table(chosen, &setup);
    if (!tf_new_game(&g, &setup)) return false;
    int delay = chosen->delay >= 0 ? chosen->delay : setup.player_count > 2 ? 200 : 350;

    view v = {.g = &g, .viewer = 0, .log = &log, .values = values};
    uint64_t thoughts = chosen->seed;  // never the same twice, or a bot that goes back to the menu does so forever
    bool leaving = false;
    while (!tf_is_over(&g) && !leaving) {
        int32_t choice = 0;
        if (tf_actor(&g) == v.viewer) {
            v.count = list_options(&g, values);
            leaving = !ask_player(&v, &choice);
        } else {
            v.count = 0;
            draw_game(&v);
            leaving = !wait_for_computer(delay);
            choice = tf_bot_choose(&g, (tf_bot_level)chosen->level, ++thoughts);
        }
        if (!leaving) tf_apply(&g, choice);
    }
    if (!leaving) {
        v.count = 0;
        listener.write(listener.context, g.winner == g.players[v.viewer].team ? "你贏了！" : "你輸了。");
        draw_game(&v);
        flushinp();
        getch();
    }
    if (log.file) fclose(log.file);
    return true;
}

static int usage(void) {
    fprintf(stderr,
            "tui_test [--character 0-9] [--enemy 0-9] [--partner 0-9] [--teams 0-1] [--relics 0-1]\n"
            "         [--custom-relics 0-1] [--level 0-2] [--delay MS] [--seed N] [--log FILE]\n"
            "Without options the game asks for the mode, the character and the level.\n"
            "In a game of four everyone needs a different character. Without custom relics\n"
            "a relic game needs enough relics of the printed game.\n");
    return 2;
}

static bool read_options(int argc, char** argv, options* out) {
    for (int i = 1; i < argc; i += 2) {
        if (i + 1 >= argc) return false;
        const char *name = argv[i], *value = argv[i + 1];
        if (strcmp(name, "--character") == 0) out->character = atoi(value);
        else if (strcmp(name, "--enemy") == 0) out->enemy = atoi(value);
        else if (strcmp(name, "--partner") == 0) out->partner = atoi(value);
        else if (strcmp(name, "--teams") == 0) out->teams = atoi(value);
        else if (strcmp(name, "--relics") == 0) out->relics = atoi(value);
        else if (strcmp(name, "--custom-relics") == 0) out->custom_relics = atoi(value);
        else if (strcmp(name, "--level") == 0) out->level = atoi(value);
        else if (strcmp(name, "--delay") == 0) out->delay = atoi(value);
        else if (strcmp(name, "--seed") == 0) out->seed = strtoull(value, NULL, 10);
        else if (strcmp(name, "--log") == 0) out->log_path = value;
        else return false;
    }
    return out->character < TF_CHARACTER_COUNT && out->enemy < TF_CHARACTER_COUNT &&
           out->partner < TF_CHARACTER_COUNT && out->level < TF_BOT_LEVELS;
}

int main(int argc, char** argv) {
    options chosen = {.character = -1, .level = -1, .enemy = -1, .partner = -1, .teams = -1, .relics = -1,
                      .custom_relics = -1, .delay = -1, .seed = (uint64_t)time(NULL)};
    if (!read_options(argc, argv, &chosen)) return usage();
    if (!screen_open()) return 1;
    // Someone who names a character on the command line gets a duel unless told otherwise.
    bool ready = chosen.character >= 0 || chosen.teams >= 0 || chosen.relics >= 0 || ask_mode(&chosen);
    if (ready && chosen.relics == 1 && chosen.custom_relics < 0)
        ready = (chosen.custom_relics = ask_custom_relics(chosen.teams == 1 ? 4 : 2)) >= 0;
    if (ready && chosen.character < 0) ready = (chosen.character = ask_character()) >= 0;
    if (ready && chosen.level < 0) ready = (chosen.level = ask_level()) >= 0;
    bool possible = !ready || play(&chosen);
    screen_close();
    return possible ? 0 : usage();
}
