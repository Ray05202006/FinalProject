#ifndef TF_STEPS_H
#define TF_STEPS_H

#include <stdint.h>

#include "tf/card_ids.h"

// Everything the engine does is a step. Decisions wait for a player; automatic
// steps run by themselves. Steps schedule further steps, so an effect that needs
// three answers is three decisions and no hidden state in between.
//
// Values: hand and discard cards are counted from 1 as a player counts them, a
// negative number is a discard card, 0 declines or stops. What a, b and c of a step
// mean is written at its handler.

// What the values of a decision stand for, so that every front end can name them.
enum tf_choice {
    TF_CHOICE_MENU,
    TF_CHOICE_CARD,         // hand card, -n discard card
    TF_CHOICE_BASIC,        // hand card, -n is a life payment that counts as a level n card
    TF_CHOICE_ENEMY_DISCARD,
    TF_CHOICE_OWN_DISCARD,
    TF_CHOICE_ULTIMATE,
    TF_CHOICE_METAMORPHOSIS,
    TF_CHOICE_SUPPLY,
    TF_CHOICE_ENEMY_SUPPLY, // a supply that the opponents buy from
    TF_CHOICE_SKILL_SUPPLY,
    TF_CHOICE_SHOWN,
    TF_CHOICE_REVEALED,     // a card lifted from a deck
    TF_CHOICE_POISON,       // a card of the poison pile, counted from its top
    TF_CHOICE_YES_NO,
    TF_CHOICE_EFFECT,       // 1 applies the effect of a card
    TF_CHOICE_AMOUNT,
    TF_CHOICE_DISTANCE,     // negative is left
    TF_CHOICE_SIDE,         // -1 left, 1 right
    TF_CHOICE_CELL,
    TF_CHOICE_CARD_KIND,    // the id of a card
    TF_CHOICE_RELIC,        // the relic beside this cell, counted from 1
    TF_CHOICE_TENTACLE,
    TF_CHOICE_TOKEN,
    TF_CHOICE_IDENTITY,
};

// X(NAME, name, kind of choice, lowest value, highest value, prompt)
#define TF_DECISIONS(X)                                                                                  \
    X(MULLIGAN, mulligan, YES_NO, 0, 1, "把起手牌洗回牌庫，重抽一次？")                                    \
    X(MENU, menu, MENU, 0, 12, "選擇行動")                                                               \
    X(FOCUS, focus, CARD, -255, 255, "專注：移除一張手牌或棄牌")                                         \
    X(PLAY_BASIC, play_basic, BASIC, -3, 255, "打出基本牌")                                              \
    X(MOVE_DIRECTION, move_direction, SIDE, -1, 1, "選擇移動方向")                                       \
    X(CHOOSE_SKILL, choose_skill, CARD, 0, 255, "選擇要使用的技能牌")                                    \
    X(PAY_BASIC, pay_basic, BASIC, -3, 255, "選擇搭配技能的基本牌")                                      \
    X(CHOOSE_ULTIMATE, choose_ultimate, CARD, 0, 255, "選擇要使用的必殺牌")                              \
    X(TAKE_ULTIMATE, take_ultimate, ULTIMATE, 1, 3, "生命低於必殺閥值，選一張必殺牌")                    \
    X(BUY, buy, SUPPLY, TF_SUPPLY_FIRST, TF_SUPPLY_LAST, "選擇要購買的牌庫")                             \
    X(USE_POISON, use_poison, CARD, 0, 255, "棄掉一張中毒牌來獲得 1 點能量")                             \
    X(USE_METAMORPHOSIS, use_metamorphosis, METAMORPHOSIS, 0, 24, "選擇要發動的蛻變牌")                  \
    X(DISCARD, discard, CARD, 0, 255, "選擇要棄掉的手牌")                                                \
    X(KNOCK_BACK, knock_back, AMOUNT, 0, 10, "選擇擊退的格數")                                           \
    X(STEP_BESIDE, step_beside, SIDE, -1, 1, "選擇要站到對手的哪一側")                                   \
    X(MOVE_ENEMY, move_enemy, DISTANCE, -10, 10, "選擇將對手移動幾格")                                   \
    X(KEEP_REVEALED, keep_revealed, YES_NO, 0, 1, "將展示的牌放回牌庫頂？（否則棄掉）")                  \
    X(SWITCH_LANE, switch_lane, CARD, 0, 255, "棄一張移動牌或通用牌，和隊友交換軌道")                    \
    X(PICK_RELIC, pick_relic, RELIC, 1, TF_MAX_CELLS, "選擇要觸發的遺跡")                                \
    X(USE_RELIC, use_relic, CARD, 0, 255, "觸發遺跡：棄一張技能牌，等級就是效果的 X")                    \
    X(RELIC_REMOVE, relic_remove, CARD, -255, 255, "淨化之火：選擇要移除的牌")                           \
    X(RELIC_RECALL, relic_recall, OWN_DISCARD, 0, 255, "記憶之鏡：選擇要拿回手牌的基本牌")               \
    X(RETELL, retell, OWN_DISCARD, 0, 255, "選擇要洗入牌庫的棄牌")                                       \
    X(TRIM, trim, CARD, -255, 255, "選擇要移除的手牌或棄牌")                                             \
    X(SEEK, seek, CARD_KIND, 0, TF_CARD_COUNT - 1, "從牌庫找一張牌加入手牌")                             \
    X(SELL, sell, CARD, 0, 255, "選擇要移除的手牌，之後抽相同數量的牌")                                  \
    X(APPLY_EFFECT, apply_effect, EFFECT, 0, 1, "要發動這張牌的效果嗎？")                                 \
    /* Little Red Riding Hood */                                                                         \
    X(OVERLOAD, overload, CARD, 0, 255, "過載燃燒：棄一張技能牌增加傷害")                                \
    X(SENSE, sense, CARD, 0, 255, "變異感應：棄一張技能牌增加射程")                                      \
    X(HOOD, hood, CARD, 0, 255, "兜帽系統：棄一張技能牌減少傷害")                                        \
    X(STORE_CARD, store_card, CARD, 1, 255, "板載緩存：選擇要存放的手牌")                                \
    X(DEVOUR, devour, SKILL_SUPPLY, 1, 3, "餓狼吞噬：從哪個技能牌庫拿牌")                                \
    /* Snow White */                                                                                     \
    X(HAND_OUT_POISON, hand_out_poison, AMOUNT, 0, 18, "將幾張中毒牌放入對手棄牌堆？")                   \
    X(BURY_POISON, bury_poison, POISON, 0, 18, "墮落之劫：選擇其中一張改為洗入對手牌庫")                 \
    X(BREW, brew, ENEMY_DISCARD, 0, 255, "醞釀之災：選擇要洗入對手牌庫的棄牌")                           \
    /* Sleeping Beauty */                                                                                \
    X(HURT_SELF, hurt_self, AMOUNT, 0, 3, "對自己造成幾點傷害來增加傷害？")                              \
    X(SPEND_AWAKEN, spend_awaken, AMOUNT, 0, 3, "花費幾個覺醒 TOKEN？")                                  \
    X(BLOOD_GIFT, blood_gift, OWN_DISCARD, 0, 255, "血祭之禮：從棄牌堆拿回一張攻擊牌")                   \
    X(WAKE_UP, wake_up, YES_NO, 0, 1, "立即進入覺醒狀態？")                                              \
    /* Alice */                                                                                          \
    X(CHOOSE_IDENTITY, choose_identity, IDENTITY, 1, 3, "選擇身份")                                      \
    X(BECOME, become, YES_NO, 0, 1, "改變身份？")                                                        \
    X(SHOW_CARD, show_card, CARD, 0, 255, "由左至右展示基本牌，每少展示一張，愛麗絲的傷害就會增加")      \
    X(COPY_SHOWN, copy_shown, SHOWN, 0, 8, "從供應牌庫獲得一張與展示的牌相同的牌")                       \
    X(REMOVE_BASIC, remove_basic, CARD, -255, 255, "移除一張基本牌來換取新的基本牌")                     \
    X(GAIN_BASIC, gain_basic, SUPPLY, 1, TF_SUPPLY_LAST, "選擇要獲得的基本牌")                           \
    X(GLIDE, glide, DISTANCE, -10, 10, "選擇移動的方向與格數")                                           \
    X(SEND_CARD, send_card, CARD, -255, 255, "選擇要洗入對手牌庫的基本牌")                               \
    /* Mulan */                                                                                          \
    X(SPEND_KI, spend_ki, AMOUNT, 0, 3, "花費幾點氣？")                                                  \
    X(KI_DRAW, ki_draw, AMOUNT, 0, TF_MAX_KI, "花費幾點氣來額外抽牌？")                                  \
    X(SWITCH_SIDE, switch_side, YES_NO, 0, 1, "將對手放到你的另一側？")                                  \
    X(REDRAW, redraw, CARD, 0, 255, "主宰命運：棄一張手牌再抽一張")                                      \
    X(KI_GUARD, ki_guard, CARD, 0, 255, "棄一張防禦牌或通用牌來減少傷害並獲得氣")                        \
    X(DISCARD_AT_EDGE, discard_at_edge, YES_NO, 0, 1, "對手在場地邊緣，隨機棄掉他的一張手牌？")          \
    /* Kaguya */                                                                                         \
    X(PURGE, purge, CARD, -255, 255, "失去 1 點生命來移除一張手牌或棄牌")                                \
    X(RETALIATE, retaliate, CARD, 0, 255, "棄一張攻擊牌或通用牌來反擊，之後抽一張牌")                    \
    X(PULL_BESIDE, pull_beside, SIDE, -1, 1, "躁動的血性：將對手放到你的哪一側")                         \
    X(STACK_REVEALED, stack_revealed, REVEALED, 0, 8, "將一張展示的牌放回牌庫頂，後放的在上面（不選就棄掉其餘的）") \
    /* Mermaid */                                                                                        \
    X(PLACE_TENTACLE, place_tentacle, CELL, 1, TF_MAX_CELLS, "選擇新觸手的位置")                         \
    X(RIDE_TENTACLE, ride_tentacle, TENTACLE, 0, TF_MAX_TENTACLES, "移動到一個觸手所在的格子並獲得防禦") \
    X(PICK_TENTACLE, pick_tentacle, TENTACLE, 0, TF_MAX_TENTACLES, "選擇要移動的觸手")                   \
    X(MOVE_TENTACLE, move_tentacle, DISTANCE, -10, 10, "選擇觸手移動的方向與格數")                       \
    X(TENTACLE_FUEL, tentacle_fuel, CARD, 0, 255, "棄一張移動牌或通用牌來移動觸手")                      \
    /* The Match Girl */                                                                                 \
    X(BOOST, boost, AMOUNT, 0, 8, "每花費 3 點能量，傷害 +1，要加多少？")                                \
    X(TRADE_LIFE, trade_life, AMOUNT, 0, 3, "失去幾點生命來抽牌？")                                      \
    X(RECYCLE_MATCHES, recycle_matches, AMOUNT, 0, 9, "從對手棄牌堆收回幾張火柴？")                      \
    X(DRIFT, drift, DISTANCE, -1, 1, "魔鬼的凝視：移動一格")                                             \
    X(CURSE, curse, AMOUNT, 0, 3, "將幾張火柴放到對手牌庫頂？")                                          \
    /* Dorothy */                                                                                        \
    X(PACK_ULTIMATE, pack_ultimate, ULTIMATE, 1, 3, "選一張必殺牌洗入牌庫")                              \
    X(COMBO, combo, YES_NO, 0, 1, "不打出基本牌，完成一次連擊？")                                        \
    X(SWAP_BASIC, swap_basic, CARD, 0, 255, "棄掉基本牌來抽牌：棄 X 張，抽 X+1 張")                              \
    X(EXECUTE, execute, CARD, 0, 255, "獲准極刑：棄移動牌或通用牌來移動對手")                            \
    X(SPEND_COMBO, spend_combo, AMOUNT, 0, TF_MAX_COMBO, "花費幾個連擊 TOKEN？")                         \
    /* Scheherazade */                                                                                   \
    X(PLACE_TOKEN, place_token, ENEMY_SUPPLY, -TF_SLOT_COUNT * 2, TF_SUPPLY_LAST, "選擇命運 TOKEN 要放的牌庫") \
    X(FLIP_TOKEN, flip_token, TOKEN, 0, TF_MAX_DESTINY, "選擇要翻成紅色的命運 TOKEN")                    \
    X(MOVE_TOKEN, move_token, TOKEN, 0, TF_MAX_DESTINY, "選擇要移動的命運 TOKEN")                        \
    X(ERASE_SUPPLY, erase_supply, ENEMY_SUPPLY, -TF_SLOT_COUNT * 2, TF_SUPPLY_LAST, "選擇一個帶有命運 TOKEN 的牌庫")

// X(NAME, name): steps without a choice
#define TF_AUTOMATIC(X)                       \
    X(OPENING_HAND, opening_hand)             \
    X(START_TURN, start_turn)                 \
    X(CLEAN_UP, clean_up)                     \
    X(END_TURN, end_turn)                     \
    X(DRAW_PHASE, draw_phase)                 \
    X(AFTER_DRAW, after_draw)                 \
    X(NEXT_TURN, next_turn)                   \
    X(REGROUP, regroup)                       \
    X(RESOLVE_ACTION, resolve_action)         \
    X(RESOLVE_SKILL, resolve_skill)           \
    X(RESOLVE_ULTIMATE, resolve_ultimate)     \
    X(USE_DONE, use_done)                     \
    X(DAMAGE, damage)                         \
    X(TAKE_DAMAGE, take_damage)               \
    X(DRAW, draw)                             \
    X(STRIKE, strike)                         \
    X(PUSH_BACK, push_back)                   \
    X(PULL, pull)                             \
    X(ALICE_STRIKE, alice_strike)             \
    X(TIDE, tide)

#define TF_STEP_ENUM_DECISION(NAME, name, choice, low, high, prompt) TF_##NAME,
#define TF_STEP_ENUM_AUTOMATIC(NAME, name) TF_DO_##NAME,

enum tf_step_kind {
    TF_DECISIONS(TF_STEP_ENUM_DECISION)
    TF_DECISION_COUNT,
    TF_LAST_DECISION = TF_DECISION_COUNT - 1,
    TF_AUTOMATIC(TF_STEP_ENUM_AUTOMATIC)
    TF_STEP_COUNT,
};

typedef struct {
    uint8_t kind;   // enum tf_step_kind
    int8_t player;  // who decides or acts
    int16_t a, b, c;
} tf_step;

#endif
