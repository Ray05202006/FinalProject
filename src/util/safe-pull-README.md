以下是包含備份和回滾功能的完整安全檢查腳本：這個完整的安全 Git Pull 腳本包含了以下功能：

## 主要特性

### 🔒 安全機制
- **自動備份**: 操作前建立帶時間戳的備份分支
- **回滾功能**: 失敗時可立即回滾到備份狀態
- **衝突預檢**: 提前檢測潛在衝突

### 🎛️ 多種選項
- **處理未提交變更**: commit、stash、reset、或繼續
- **多種 pull 方式**: rebase、merge、逐步合併
- **失敗處理**: 手動解決、回滾、或重置

### 📊 詳細分析
- 顯示新 commits 列表和作者
- 列出影響的檔案
- 檢測潛在衝突

## 使用方法

### 基本使用
```bash
# 設定執行權限
chmod +x safe-pull.sh

# 標準執行
./safe-pull.sh

# 自動處理未提交變更
./safe-pull.sh --auto-stash

# 強制建立備份
./safe-pull.sh --force-backup

# 預覽操作（不實際執行）
./safe-pull.sh --dry-run
```

### 常用組合
```bash
# 最安全的方式
./safe-pull.sh --force-backup --auto-stash

# 快速預覽
./safe-pull.sh --dry-run
```

## 互動選項說明

### 處理未提交變更時：
1. **提交變更** - 將變更加入 Git 歷史
2. **暫存變更** - 使用 git stash 臨時保存
3. **放棄變更** - 危險！會丟失所有未提交工作
4. **繼續** - 可能導致衝突，但保留變更
5. **退出** - 安全退出腳本

### Pull 方式選擇：
1. **Rebase Pull** - 保持線性歷史（推薦）
2. **Merge Pull** - 建立合併節點
3. **逐步合併** - Cherry-pick 每個 commit
4. **取消操作** - 安全退出

### 📥 安裝腳本

```bash
# 下載並設定權限（將上面的腳本內容保存為文件）
chmod +x safe-pull.sh
```

### 🚀 實際使用場景

#### 場景一：日常更新 main 分支
```bash
# 最安全的方式
./safe-pull.sh --force-backup --auto-stash
```

#### 場景二：合併複雜的 PR 之前
```bash
# 先預覽
./safe-pull.sh --dry-run

# 然後謹慎執行
./safe-pull.sh --force-backup
# 選擇逐步合併選項
```
