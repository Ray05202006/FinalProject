#!/bin/bash
# 安全 Git Pull 腳本 - 包含備份和回滾功能，並提供關閉 emoji 選項
# 使用方法: ./safe-pull.sh [選項]
# 選項: --force-backup    強制建立備份
#       --auto-stash      自動暫存未提交的變更
#       --dry-run         僅顯示會發生什麼，不實際執行
#       --no-emoji        關閉 emoji 輸出
#       -h, --help        顯示幫助

set -e  # 遇到錯誤立即退出

# 顏色定義（如不需要顏色可自行註解或移除）
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 參數解析
FORCE_BACKUP=false
AUTO_STASH=false
DRY_RUN=false
NO_EMOJI=false

while [[ $# -gt 0 ]]; do
    case $1 in
        --force-backup)
            FORCE_BACKUP=true
            shift
            ;;
        --auto-stash)
            AUTO_STASH=true
            shift
            ;;
        --dry-run)
            DRY_RUN=true
            shift
            ;;
        --no-emoji)
            NO_EMOJI=true
            shift
            ;;
        -h|--help)
            echo "使用方法: $0 [選項]"
            echo "選項:"
            echo "  --force-backup   強制建立備份分支"
            echo "  --auto-stash     自動暫存未提交的變更"
            echo "  --dry-run        僅顯示會發生什麼，不實際執行"
            echo "  --no-emoji       關閉 emoji 輸出"
            echo "  -h, --help       顯示此幫助資訊"
            exit 0
            ;;
        *)
            echo -e "${RED}[ERROR] 未知選項: $1${NC}"
            exit 1
            ;;
    esac
done

# 用於在日誌前綴插入 emoji（可關閉）
emoji_or_empty() {
    local sym="$1"
    if [ "$NO_EMOJI" = false ]; then
        echo -e "$sym "
    else
        echo ""
    fi
}

# 日誌函式
log_info() {
    # 前綴 [INFO]
    local prefix="[INFO]"
    local sym
    sym="$(emoji_or_empty "ℹ️")"
    echo -e "${BLUE}${sym}${prefix}  $1${NC}"
}

log_success() {
    local prefix="[SUCCESS]"
    local sym
    sym="$(emoji_or_empty "✅")"
    echo -e "${GREEN}${sym}${prefix} $1${NC}"
}

log_warning() {
    local prefix="[WARN]"
    local sym
    sym="$(emoji_or_empty "⚠️")"
    echo -e "${YELLOW}${sym}${prefix} $1${NC}"
}

log_error() {
    local prefix="[ERROR]"
    local sym
    sym="$(emoji_or_empty "❌")"
    echo -e "${RED}${sym}${prefix} $1${NC}"
}

# 檢查是否在 Git repository 中
check_git_repo() {
    if ! git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        log_error "當前目錄不是 Git repository"
        exit 1
    fi
}

# 建立備份分支
create_backup() {
    # 只用日期與當前分支名，不包含 emoji
    local timestamp
    timestamp=$(date +%Y%m%d-%H%M%S)
    local current_branch
    current_branch=$(git branch --show-current)
    local backup_name="backup-${timestamp}-${current_branch}"
    
    if [ "$DRY_RUN" = true ]; then
        log_info "DRY-RUN: 將建立備份分支: $backup_name"
        echo "$backup_name"
        return
    fi
    
    # 建立備份分支
    if git branch "$backup_name" >/dev/null 2>&1; then
        log_success "已建立備份分支: $backup_name"
        echo "$backup_name"
    else
        log_error "無法建立備份分支: $backup_name"
        exit 1
    fi
}

# 回滾到備份分支
rollback_to_backup() {
    local backup_branch="$1"
    log_warning "正在回滾到備份分支: $backup_branch"
    
    if [ "$DRY_RUN" = true ]; then
        log_info "DRY-RUN: 將回滾到 $backup_branch"
        return
    fi
    
    if git checkout "$backup_branch" >/dev/null 2>&1; then
        log_success "已回滾到備份分支: $backup_branch"
        echo "如果確認回滾成功，可以刪除原分支並重命名："
        echo "  git branch -D <原分支名>"
        echo "  git checkout -b <原分支名>"
        echo "  git branch -d $backup_branch"
    else
        log_error "回滾失敗: 無法切換到 $backup_branch"
    fi
}

# 檢查工作目錄狀態
check_working_directory() {
    log_info "檢查工作目錄狀態..."
    
    if ! git diff-index --quiet HEAD --; then
        log_warning "工作目錄有未提交的變更："
        git status --porcelain
        
        if [ "$AUTO_STASH" = true ]; then
            log_info "自動暫存變更..."
            if [ "$DRY_RUN" = false ]; then
                git stash push -m "safe-pull auto-stash $(date)"
                log_success "變更已暫存"
                return 0
            else
                log_info "DRY-RUN: 將自動暫存變更"
                return 0
            fi
        fi
        
        echo ""
        echo "選項:"
        echo "1) 提交變更 (commit)"
        echo "2) 暫存變更 (stash)"
        echo "3) 放棄變更 (reset --hard)"
        echo "4) 繼續 (可能會有衝突)"
        echo "5) 退出"
        
        read -p "請選擇 (1-5): " choice
        case $choice in
            1)
                if [ "$DRY_RUN" = false ]; then
                    git add .
                    read -p "請輸入 commit 訊息: " commit_msg
                    git commit -m "$commit_msg"
                    log_success "變更已提交"
                else
                    log_info "DRY-RUN: 將提交所有變更"
                fi
                ;;
            2)
                if [ "$DRY_RUN" = false ]; then
                    read -p "請輸入 stash 訊息 (可選): " stash_msg
                    git stash push -m "${stash_msg:-safe-pull stash $(date)}"
                    log_success "變更已暫存"
                else
                    log_info "DRY-RUN: 將暫存變更"
                fi
                ;;
            3)
                log_warning "這將放棄所有未提交的變更！"
                read -p "確定要繼續嗎？(yes/NO) " confirm
                if [[ $confirm == "yes" ]]; then
                    if [ "$DRY_RUN" = false ]; then
                        git reset --hard HEAD
                        log_success "已放棄所有變更"
                    else
                        log_info "DRY-RUN: 將放棄所有變更"
                    fi
                else
                    log_info "操作已取消"
                    exit 0
                fi
                ;;
            4)
                log_warning "繼續執行，但可能會遇到衝突"
                ;;
            5)
                log_info "用戶取消操作"
                exit 0
                ;;
            *)
                log_error "無效選擇"
                exit 1
                ;;
        esac
    else
        log_success "工作目錄乾淨"
    fi
}

# 獲取並分析遠程變更
analyze_remote_changes() {
    log_info "獲取遠程更新..."
    
    if [ "$DRY_RUN" = false ]; then
        git fetch origin
    else
        log_info "DRY-RUN: 將執行 git fetch origin"
    fi
    
    log_info "分析遠程變更..."
    
    local current_branch
    current_branch=$(git branch --show-current)
    log_info "當前分支: $current_branch"
    
    local new_commits
    if [ "$DRY_RUN" = false ]; then
        new_commits=$(git log HEAD..origin/main --oneline | wc -l)
    else
        new_commits=3
    fi
    
    if [ "$new_commits" -eq 0 ]; then
        log_success "沒有新的變更需要合併"
        return 1
    fi
    
    echo ""
    # 改為純文字摘要，不使用 emoji
    echo "[SUMMARY] 變更摘要:"
    echo "   新 commits 數量: $new_commits"
    
    if [ "$DRY_RUN" = false ]; then
        echo "   新 commits 列表:"
        git log HEAD..origin/main --pretty=format:"     %h %an %s" | head -10
        if [ "$new_commits" -gt 10 ]; then
            echo "     ... 還有 $((new_commits - 10)) 個 commits"
        fi
        
        echo ""
        echo "   影響的檔案:"
        git diff --name-only HEAD origin/main | head -20 | sed 's/^/     /'
        
        local affected_files
        affected_files=$(git diff --name-only HEAD origin/main | wc -l)
        if [ "$affected_files" -gt 20 ]; then
            echo "     ... 還有 $((affected_files - 20)) 個檔案"
        fi
        
        echo ""
        echo "   潛在衝突檢查:"
        local potential_conflicts
        potential_conflicts=$(git merge-tree $(git merge-base HEAD origin/main) HEAD origin/main 2>/dev/null | grep -c "<<<<<<< " || echo 0)
        if [ "$potential_conflicts" -gt 0 ]; then
            log_warning "發現 $potential_conflicts 個可能的衝突"
        else
            log_success "未發現明顯的衝突"
        fi
    else
        echo "   DRY-RUN: 將顯示詳細的變更資訊"
    fi
    
    return 0
}

# 執行 pull 操作
execute_pull() {
    local backup_branch="$1"
    
    echo ""
    echo "[ACTION] Pull 選項:"
    echo "1) git pull --rebase origin main (推薦)"
    echo "2) git pull origin main (merge)"
    echo "3) 逐步合併 (cherry-pick)"
    echo "4) 取消操作"
    
    read -p "請選擇 pull 方式 (1-4): " pull_choice
    
    case $pull_choice in
        1)
            log_info "執行 rebase pull..."
            if [ "$DRY_RUN" = false ]; then
                if git pull --rebase origin main; then
                    log_success "Rebase pull 完成"
                else
                    log_error "Rebase pull 失敗"
                    handle_pull_failure "$backup_branch"
                    return 1
                fi
            else
                log_info "DRY-RUN: 將執行 git pull --rebase origin main"
            fi
            ;;
        2)
            log_info "執行 merge pull..."
            if [ "$DRY_RUN" = false ]; then
                if git pull origin main; then
                    log_success "Merge pull 完成"
                else
                    log_error "Merge pull 失敗"
                    handle_pull_failure "$backup_branch"
                    return 1
                fi
            else
                log_info "DRY-RUN: 將執行 git pull origin main"
            fi
            ;;
        3)
            log_info "開始逐步合併..."
            if [ "$DRY_RUN" = false ]; then
                perform_cherry_pick_merge "$backup_branch"
            else
                log_info "DRY-RUN: 將執行逐步 cherry-pick 合併"
            fi
            ;;
        4)
            log_info "用戶取消操作"
            exit 0
            ;;
        *)
            log_error "無效選擇"
            exit 1
            ;;
    esac
}

# 處理 pull 失敗
handle_pull_failure() {
    local backup_branch="$1"
    
    echo ""
    log_error "Pull 操作失敗！"
    echo ""
    echo "選項:"
    echo "1) 查看衝突並手動解決"
    echo "2) 中止操作並回滾到備份"
    echo "3) 重置到遠程狀態 (危險)"
    
    read -p "請選擇 (1-3): " failure_choice
    
    case $failure_choice in
        1)
            log_info "當前衝突狀態:"
            git status
            echo ""
            echo "請手動解決衝突後執行:"
            echo "  git add <解決的檔案>"
            echo "  git rebase --continue  (如果使用 rebase)"
            echo "  git commit  (如果使用 merge)"
            ;;
        2)
            rollback_to_backup "$backup_branch"
            ;;
        3)
            log_warning "這將放棄所有本地變更！"
            read -p "確定要重置到遠程狀態嗎？(yes/NO) " confirm
            if [[ $confirm == "yes" ]]; then
                git reset --hard origin/main
                log_warning "已重置到遠程狀態"
            fi
            ;;
    esac
}

# 逐步合併功能
perform_cherry_pick_merge() {
    local backup_branch="$1"
    
    local commits
    commits=$(git log --reverse origin/main ^HEAD --pretty=format:"%h")
    
    for commit in $commits; do
        echo ""
        log_info "正在處理 commit: $commit"
        git log --oneline -1 $commit
        
        read -p "是否要合併此 commit？(y/n/quit) " choice
        case $choice in
            y|Y|"")
                if git cherry-pick $commit; then
                    log_success "成功合併 $commit"
                else
                    log_warning "合併 $commit 時發生衝突"
                    echo "請解決衝突後選擇操作:"
                    echo "1) 繼續 (continue)"
                    echo "2) 跳過 (skip)"  
                    echo "3) 中止並回滾 (abort)"
                    
                    read -p "選擇 (1-3): " conflict_choice
                    case $conflict_choice in
                        1)
                            read -p "解決衝突後按 Enter 繼續..."
                            git cherry-pick --continue
                            ;;
                        2)
                            git cherry-pick --skip
                            log_info "已跳過 $commit"
                            ;;
                        3)
                            git cherry-pick --abort
                            rollback_to_backup "$backup_branch"
                            return 1
                            ;;
                    esac
                fi
                ;;
            n|N)
                log_info "跳過 $commit"
                ;;
            quit|q|Q)
                log_info "用戶終止合併"
                return 0
                ;;
        esac
    done
    
    log_success "逐步合併完成"
}

# 清理和總結
cleanup_and_summary() {
    local backup_branch="$1"
    
    echo ""
    echo "[DONE] 操作完成！"
    echo ""
    echo "[SUMMARY] 操作摘要:"
    echo "   備份分支: $backup_branch"
    echo "   當前分支: $(git branch --show-current)"
    echo "   最新 commit: $(git log --oneline -1)"
    
    echo ""
    echo "[CLEANUP] 清理選項:"
    echo "1) 保留備份分支"
    echo "2) 刪除備份分支"
    
    read -p "請選擇 (1-2): " cleanup_choice
    
    case $cleanup_choice in
        1)
            log_info "備份分支已保留: $backup_branch"
            echo "如果確認一切正常，可以稍後刪除:"
            echo "  git branch -d $backup_branch"
            ;;
        2)
            if [ "$DRY_RUN" = false ]; then
                # 確保分支名稱純文字（去除 ANSI 顏色碼）
                local clean_branch_name
                clean_branch_name=$(echo "$backup_branch" | sed 's/\x1b\[[0-9;]*m//g')
                
                if git branch -d "$clean_branch_name" 2>/dev/null; then
                    log_success "備份分支已刪除: $clean_branch_name"
                elif git branch -D "$clean_branch_name" 2>/dev/null; then
                    log_success "備份分支已強制刪除: $clean_branch_name"
                else
                    log_error "無法刪除備份分支: $clean_branch_name"
                    echo "您可以手動刪除:"
                    echo "  git branch -d $clean_branch_name"
                fi
            else
                log_info "DRY-RUN: 將刪除備份分支"
            fi
            ;;
    esac
}

# 主程序
main() {
    echo "安全 Git Pull 腳本啟動"
    echo "======================="
    
    if [ "$DRY_RUN" = true ]; then
        log_warning "DRY-RUN 模式 - 不會實際執行變更"
    fi
    
    check_git_repo
    
    # 2. 建立備份（如果需要）
    local backup_branch=""
    if [ "$FORCE_BACKUP" = true ] || [ "$DRY_RUN" = true ]; then
        backup_branch=$(create_backup)
    fi
    
    # 3. 檢查工作目錄
    check_working_directory
    
    # 4. 分析遠程變更
    if ! analyze_remote_changes; then
        exit 0
    fi
    
    # 5. 如果還沒有備份，現在建立
    if [ -z "$backup_branch" ]; then
        backup_branch=$(create_backup)
    fi
    
    # 6. 執行 pull
    execute_pull "$backup_branch"
    
    # 7. 清理和總結
    cleanup_and_summary "$backup_branch"
    
    log_success "腳本執行完成"
}

# 執行主程序
main "$@"
