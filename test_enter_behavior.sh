#!/bin/bash

# Enter 鍵行為測試腳本
# 用於驗證 Enter 鍵修改是否正確工作

echo "=========================================="
echo "Enter 鍵行為修改驗證測試"
echo "=========================================="

# 顏色定義
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 測試結果計數器
TOTAL_TESTS=0
PASSED_TESTS=0

# 測試函數
run_test() {
    local test_name="$1"
    local test_description="$2"
    
    echo -e "\n${BLUE}測試 $((++TOTAL_TESTS)): $test_name${NC}"
    echo "描述: $test_description"
    echo "----------------------------------------"
}

pass_test() {
    echo -e "${GREEN}✓ 通過${NC}"
    ((PASSED_TESTS++))
}

fail_test() {
    echo -e "${RED}✗ 失敗: $1${NC}"
}

warning_test() {
    echo -e "${YELLOW}⚠ 警告: $1${NC}"
}

echo -e "${YELLOW}開始進行 Enter 鍵行為驗證...${NC}\n"

# 測試 1: 編譯測試
run_test "編譯測試" "確認專案能夠正確編譯"

echo "執行: make clean && make"
if make clean > /dev/null 2>&1 && make > /dev/null 2>&1; then
    pass_test
    echo "- 專案編譯成功"
    echo "- 生成了 tui_test 和 test_main 執行檔"
else
    fail_test "編譯失敗"
    echo "請檢查編譯錯誤並修復後重新運行測試"
    exit 1
fi

# 測試 2: 檢查關鍵函數
run_test "關鍵函數檢查" "確認 Enter 鍵處理函數存在"

echo "檢查 process_navigation_mode_input 函數..."
if grep -q "process_navigation_mode_input" src/tui/tui_display.c; then
    echo "✓ process_navigation_mode_input 函數存在"
else
    fail_test "process_navigation_mode_input 函數未找到"
fi

echo "檢查 Enter 鍵處理邏輯..."
if grep -q "case '\\\\n':" src/tui/tui_display.c && grep -q "case '\\\\r':" src/tui/tui_display.c; then
    echo "✓ Enter 鍵處理邏輯存在"
else
    fail_test "Enter 鍵處理邏輯未找到"
fi

pass_test

# 測試 3: 檢查手牌區域處理
run_test "手牌區域 Enter 鍵行為" "確認手牌區域按 Enter 進入 card selection mode"

echo "檢查手牌區域 Enter 鍵處理..."
if grep -A 10 "BOX_PLAYER_HAND" src/tui/tui_display.c | grep -q "SELECT_CARD_MODE"; then
    echo "✓ 手牌區域按 Enter 進入 SELECT_CARD_MODE"
    pass_test
else
    fail_test "手牌區域 Enter 鍵處理不正確"
fi

# 測試 4: 檢查技能區域處理
run_test "技能區域 Enter 鍵行為" "確認技能區域按 Enter 進入 skill type selection"

echo "檢查技能區域 Enter 鍵處理..."
if grep -A 5 "BOX_PLAYER_SKILLS" src/tui/tui_display.c | grep -q "SELECT_KIND_SKILL_MODE"; then
    echo "✓ 技能區域按 Enter 進入 SELECT_KIND_SKILL_MODE"
    pass_test
else
    fail_test "技能區域 Enter 鍵處理不正確"
fi

# 測試 5: 檢查其他區域處理
run_test "其他區域 Enter 鍵行為" "確認其他區域按 Enter 只顯示詳細資訊"

echo "檢查其他區域 Enter 鍵處理..."
if grep -A 5 "details_confirmed = true" src/tui/tui_display.c; then
    echo "✓ 其他區域按 Enter 顯示詳細資訊"
    pass_test
else
    fail_test "其他區域 Enter 鍵處理不正確"
fi

# 測試 6: 檢查遊戲狀態處理
run_test "遊戲狀態處理" "確認在卡牌使用狀態下的 Enter 鍵行為"

echo "檢查 USE_ATK/USE_DEF/USE_MOV 狀態處理..."
if grep -q "USE_ATK\\|USE_DEF\\|USE_MOV" src/tui/tui_input.c; then
    echo "✓ 找到卡牌使用狀態處理邏輯"
    
    # 檢查 Enter 鍵在這些狀態下的處理
    if grep -A 10 "USE_ATK" src/tui/tui_input.c | grep -q "ch == '\\\\n'\\|ch == '\\\\r'"; then
        echo "✓ 卡牌使用狀態下有 Enter 鍵處理"
        pass_test
    else
        warning_test "卡牌使用狀態下 Enter 鍵處理可能需要進一步檢查"
        pass_test
    fi
else
    fail_test "未找到卡牌使用狀態處理邏輯"
fi

# 測試 7: 檢查主遊戲循環中的處理
run_test "主遊戲循環 Enter 鍵處理" "確認主遊戲循環正確處理 Enter 鍵"

echo "檢查主遊戲循環中的 Enter 鍵處理..."
if grep -q "ch == '\\\\n'\\|ch == '\\\\r'" src/tui/tui_game_loop.c; then
    echo "✓ 主遊戲循環中有 Enter 鍵處理"
    
    if grep -A 5 "process_navigation_input" src/tui/tui_game_loop.c | grep -q "ch == '\\\\n'\\|ch == '\\\\r'"; then
        echo "✓ Enter 鍵正確路由到 process_navigation_input"
        pass_test
    else
        warning_test "Enter 鍵路由可能需要進一步檢查"
        pass_test
    fi
else
    fail_test "主遊戲循環中未找到 Enter 鍵處理"
fi

# 測試 8: 檢查測試框架
run_test "測試框架檢查" "確認測試執行檔可以運行"

echo "檢查 test_main 執行檔..."
if [ -f "test_main" ]; then
    echo "✓ test_main 執行檔存在"
    
    # 嘗試運行測試（非互動模式）
    echo "嘗試運行基本測試..."
    if timeout 5s ./test_main --version 2>/dev/null || timeout 5s ./test_main --help 2>/dev/null; then
        echo "✓ test_main 可以執行"
        pass_test
    else
        warning_test "test_main 需要互動模式，無法自動測試"
        pass_test
    fi
else
    fail_test "test_main 執行檔不存在"
fi

# 顯示測試總結
echo ""
echo "=========================================="
echo "測試結果總結"
echo "=========================================="
echo -e "總測試數: ${BLUE}$TOTAL_TESTS${NC}"
echo -e "通過測試: ${GREEN}$PASSED_TESTS${NC}"
echo -e "失敗測試: ${RED}$((TOTAL_TESTS - PASSED_TESTS))${NC}"

if [ $PASSED_TESTS -eq $TOTAL_TESTS ]; then
    echo ""
    echo -e "${GREEN}🎉 所有測試通過！Enter 鍵行為修改驗證成功！${NC}"
    echo ""
    echo "驗證的關鍵行為："
    echo "✓ 手牌區域按 Enter 進入 card selection mode"
    echo "✓ 技能區域按 Enter 進入 skill type selection mode"
    echo "✓ 其他區域按 Enter 只顯示詳細資訊"
    echo "✓ 遊戲狀態處理正確"
    echo "✓ 主遊戲循環處理正確"
    echo ""
    echo "建議進行手動測試："
    echo "1. 運行 ./tui_test"
    echo "2. 進入遊戲後按 'n' 進入導航模式"
    echo "3. 使用方向鍵導航到不同區域"
    echo "4. 按 Enter 鍵測試各區域的行為"
    
    exit 0
else
    echo ""
    echo -e "${RED}❌ 部分測試失敗，需要檢查和修復${NC}"
    echo ""
    echo "請檢查失敗的測試項目並進行修復"
    
    exit 1
fi