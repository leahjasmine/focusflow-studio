#include "../include/StudyRoomManager.h"
#include "../include/Exceptions.h"
#include "../include/StringUtils.h"
#include <algorithm>

namespace FocusFlow {

StudyRoomManager::StudyRoomManager(const std::string& dataDir)
    : tasksPath_(dataDir + "\\tasks.dat"),
      historyPath_(dataDir + "\\history.dat"),
      configPath_(dataDir + "\\config.dat"),
      playlistPath_(dataDir + "\\playlist.dat"),
      timer_(25),
      selectedTaskId_(-1) {}

void StudyRoomManager::initPolymorphicScenes() {
    scenes_.clear();
    scenes_.push_back(std::make_unique<ExamDeskScene>());
    scenes_.push_back(std::make_unique<RainyLibraryScene>());
    scenes_.push_back(std::make_unique<AmberCafeScene>());
    scenes_.push_back(std::make_unique<ForestBonsaiScene>());
    scenes_.push_back(std::make_unique<MaydayCabinScene>());
}

void StudyRoomManager::initialize() {
    initPolymorphicScenes();

    if (FileStorage::fileExists(configPath_)) {
        config_ = FileStorage::loadConfig(configPath_);
        if (config_.activeSceneIndex < 0 ||
            config_.activeSceneIndex >= static_cast<int>(scenes_.size())) {
            config_.activeSceneIndex = 0;
        }
        if (config_.defaultFocusMinutes < 1 || config_.defaultFocusMinutes > 240) {
            config_.defaultFocusMinutes = 25;
        }
    }

    timer_.setFocusDurationMinutes(config_.defaultFocusMinutes);
    StudyTask::setGlobalCompletedPomodoros(config_.totalPomodoroCount);

    bool hasTasks = false;
    if (FileStorage::fileExists(tasksPath_)) {
        tasks_ = FileStorage::loadTasks(tasksPath_);
        hasTasks = !tasks_.empty();
    }
    if (!hasTasks) {
        seedDefaultExamTasks();
    }

    if (FileStorage::fileExists(historyPath_)) {
        history_ = FileStorage::loadHistory(historyPath_);
    } else {
        seedDefaultHistory();
    }

    if (!tasks_.empty()) {
        selectedTaskId_ = tasks_.front()->getId();
        for (const auto& t : tasks_) {
            if (!t->isFinished()) {
                selectedTaskId_ = t->getId();
                break;
            }
        }
    }

    saveAll();
}

void StudyRoomManager::saveAll() const {
    FileStorage::saveTasks(tasksPath_, tasks_);
    FileStorage::saveHistory(historyPath_, history_);
    FileStorage::saveConfig(configPath_, config_);
}

const StudyScene& StudyRoomManager::getSceneAt(size_t index) const {
    if (index >= scenes_.size()) {
        throw OutOfBoundsException("访问自习室场景越界：index=" + std::to_string(index));
    }
    return *scenes_[index];
}

const StudyScene& StudyRoomManager::getActiveScene() const {
    return getSceneAt(static_cast<size_t>(config_.activeSceneIndex));
}

void StudyRoomManager::setActiveSceneIndex(int index) {
    if (scenes_.empty()) return;
    int n = static_cast<int>(scenes_.size());
    int wrapped = ((index % n) + n) % n;
    config_.activeSceneIndex = wrapped;
    FileStorage::saveConfig(configPath_, config_);
}

int StudyRoomManager::quickAddTask(const std::wstring& rawInput, const std::wstring& defaultSubjectTag) {
    std::wstring clean = StringUtils::trim(rawInput);
    if (clean.empty()) {
        throw InvalidInputException("请输入要添加的考研学习任务内容（不能为空）！");
    }

    // 智能识别任务前缀或标签自动构建不同多态派生子类：
    // 若包含“打卡/背单词/每日” -> DailyHabitTask；若包含“真题/模考/套卷” -> MockPaperTask；其余 -> ExamSubjectTask
    std::wstring tag = StringUtils::trim(defaultSubjectTag);
    if (tag.empty()) tag = L"#考研数学";

    if (clean.find(L"英语") != std::wstring::npos || clean.find(L"单词") != std::wstring::npos ||
        clean.find(L"阅读") != std::wstring::npos) {
        if (defaultSubjectTag.empty()) tag = L"#考研英语";
    } else if (clean.find(L"政治") != std::wstring::npos || clean.find(L"肖四") != std::wstring::npos ||
               clean.find(L"肖八") != std::wstring::npos) {
        if (defaultSubjectTag.empty()) tag = L"#考研政治";
    } else if (clean.find(L"408") != std::wstring::npos || clean.find(L"专业课") != std::wstring::npos ||
               clean.find(L"数据结构") != std::wstring::npos) {
        if (defaultSubjectTag.empty()) tag = L"#专业课";
    }

    std::unique_ptr<StudyTask> newTask;
    if (clean.find(L"单词") != std::wstring::npos || clean.find(L"打卡") != std::wstring::npos ||
        clean.find(L"每日") != std::wstring::npos) {
        newTask = std::make_unique<DailyHabitTask>(clean, tag, 2, 7);
    } else if (clean.find(L"真题") != std::wstring::npos || clean.find(L"模考") != std::wstring::npos ||
               clean.find(L"套卷") != std::wstring::npos) {
        newTask = std::make_unique<MockPaperTask>(clean, tag, 4, 130);
    } else {
        newTask = std::make_unique<ExamSubjectTask>(clean, tag, 3, L"专项突破");
    }

    return addPolymorphicTask(std::move(newTask));
}

int StudyRoomManager::addPolymorphicTask(std::unique_ptr<StudyTask> task) {
    if (!task) {
        throw InvalidInputException("任务对象指针为空！");
    }
    task->validate(); // 多态校验
    int id = task->getId();
    tasks_.insert(tasks_.begin(), std::move(task));
    selectedTaskId_ = id;
    saveAll();
    return id;
}

void StudyRoomManager::toggleTaskFinishedById(int taskId) {
    StudyTask* t = findTaskById(taskId);
    if (!t) {
        throw OutOfBoundsException("未找到 ID=#" + std::to_string(taskId) + " 的学习任务！");
    }
    t->toggleFinished();
    saveAll();
}

void StudyRoomManager::deleteTaskById(int taskId) {
    for (auto it = tasks_.begin(); it != tasks_.end(); ++it) {
        if (*it && (*it)->getId() == taskId) {
            tasks_.erase(it);
            if (selectedTaskId_ == taskId) {
                selectedTaskId_ = tasks_.empty() ? -1 : tasks_.front()->getId();
            }
            saveAll();
            return;
        }
    }
    throw OutOfBoundsException("删除失败：学习任务 ID=#" + std::to_string(taskId) + " 不存在！");
}

const StudyTask& StudyRoomManager::getTaskAt(size_t index) const {
    if (index >= tasks_.size()) {
        throw OutOfBoundsException(
            "任务容器越界访问：请求下标 index=" + std::to_string(index) +
            "，但当前任务总数为 " + std::to_string(tasks_.size()) + "！");
    }
    return *tasks_[index];
}

StudyTask* StudyRoomManager::findTaskById(int taskId) {
    for (auto& t : tasks_) {
        if (t && t->getId() == taskId) return t.get();
    }
    return nullptr;
}

const StudyTask* StudyRoomManager::findTaskById(int taskId) const {
    for (const auto& t : tasks_) {
        if (t && t->getId() == taskId) return t.get();
    }
    return nullptr;
}

std::vector<const StudyTask*> StudyRoomManager::queryTasks(const std::wstring& tagFilter) const {
    std::vector<const StudyTask*> out;
    for (const auto& t : tasks_) {
        if (!t) continue;
        if (!tagFilter.empty() && t->getSubjectTag() != tagFilter) {
            continue;
        }
        out.push_back(t.get());
    }
    return out;
}

void StudyRoomManager::applyCustomFocusMinutes(int minutes) {
    timer_.setFocusDurationMinutes(minutes);
    config_.defaultFocusMinutes = minutes;
    FileStorage::saveConfig(configPath_, config_);
}

std::wstring StudyRoomManager::completeCurrentFocusSession(bool /*manualEarlyFinish*/) {
    int mins = timer_.getFocusDurationMinutes();
    const StudyScene& scene = getActiveScene();
    int points = static_cast<int>(mins * scene.getFocusScoreMultiplier() + 0.5);

    StudyTask* boundTask = findTaskById(selectedTaskId_);
    if (!boundTask && !tasks_.empty()) {
        boundTask = tasks_.front().get();
        selectedTaskId_ = boundTask->getId();
    }

    std::wstring polySettlementMsg;
    std::wstring taskTitle = L"自由沉浸自习";
    std::wstring subjectTag = L"#自由专注";

    if (boundTask) {
        taskTitle  = boundTask->getTitle();
        subjectTag = boundTask->getSubjectTag();
        // 核心多态调用：根据具体任务子类执行专属结算逻辑！
        polySettlementMsg = boundTask->onPomodoroCompleted(mins);
    } else {
        StudyTask::addGlobalCompletedPomodoro(1);
        polySettlementMsg = L"完成一轮自由沉浸专注（" + std::to_wstring(mins) + L" 分钟）！";
    }

    config_.totalPomodoroCount = StudyTask::getGlobalCompletedPomodoros();
    config_.totalFocusPoints  += points;

    FocusSessionRecord rec;
    rec.finishedAt      = StringUtils::currentDateTimeString();
    rec.sceneName       = scene.getSceneName();
    rec.taskTitle       = taskTitle;
    rec.subjectTag      = subjectTag;
    rec.durationMinutes = mins;
    rec.earnedPoints    = points;
    history_.insert(history_.begin(), rec);

    // 完成专注后自动切入 5 分钟课间小憩待命（用户也可随时切回专注）
    timer_.resetCurrentPhase();
    saveAll();

    return polySettlementMsg + L"\r\n场景加成（" + scene.getSceneName() +
           L"）：获得 +" + std::to_wstring(points) + L" 专注能量分！";
}

void StudyRoomManager::setExamTargetDate(const std::wstring& dateStr) {
    std::wstring clean = StringUtils::trim(dateStr);
    int dummyDays = 0;
    std::string err;
    if (!StringUtils::calcDaysUntil(clean, dummyDays, err)) {
        throw InvalidInputException(err);
    }
    config_.examDate = clean;
    FileStorage::saveConfig(configPath_, config_);
}

int StudyRoomManager::getDaysUntilExam() const {
    int days = 0;
    std::string err;
    if (StringUtils::calcDaysUntil(config_.examDate, days, err)) {
        return days;
    }
    return 10;
}

int StudyRoomManager::getTodayFocusedMinutes() const {
    std::wstring today = StringUtils::currentDateString();
    int sum = 0;
    for (const auto& r : history_) {
        if (r.finishedAt.size() >= 10 && r.finishedAt.substr(0, 10) == today) {
            sum += r.durationMinutes;
        }
    }
    return sum;
}

void StudyRoomManager::importTasksFromFile(const std::string& externalFile) {
    auto imported = FileStorage::loadTasks(externalFile);
    if (imported.empty()) {
        throw FileStorageException("导入文件中未包含任何有效学习任务: " + externalFile);
    }
    for (auto& item : imported) {
        item->assignPersistedId(StudyTask::peekNextId());
        StudyTask::resetNextId(StudyTask::peekNextId() + 1);
        tasks_.push_back(std::move(item));
    }
    saveAll();
}

void StudyRoomManager::exportStudyCsv(const std::string& csvPath) const {
    FileStorage::exportReportCsv(csvPath, tasks_, history_);
}

void StudyRoomManager::saveMusicPlaylist(const std::vector<MusicTrack>& tracks) const {
    FileStorage::savePlaylist(playlistPath_, tracks);
}

std::vector<MusicTrack> StudyRoomManager::loadMusicPlaylist() const {
    if (FileStorage::fileExists(playlistPath_)) {
        return FileStorage::loadPlaylist(playlistPath_);
    }
    return {};
}

void StudyRoomManager::seedDefaultExamTasks() {
    tasks_.clear();
    StudyTask::resetNextId(101);
    config_.totalPomodoroCount = 12;
    config_.totalFocusPoints   = 360;
    StudyTask::setGlobalCompletedPomodoros(12);

    tasks_.push_back(std::make_unique<ExamSubjectTask>(
        L"高数多元微分与二重积分强化刷题", L"#考研数学", 4, L"张宇1000题", 2, 50, false));
    tasks_.push_back(std::make_unique<DailyHabitTask>(
        L"墨墨背考研核心高频词汇 150 个", L"#考研英语", 2, 18, 1, 25, false));
    tasks_.push_back(std::make_unique<MockPaperTask>(
        L"2024年英语一阅读理解 Text 1-4 全真限时", L"#考研英语", 3, 78, 1, 50, false));
    tasks_.push_back(std::make_unique<ExamSubjectTask>(
        L"肖秀荣四套卷马原分析题核心背诵", L"#考研政治", 3, L"肖四必背", 2, 50, false));
    tasks_.push_back(std::make_unique<ExamSubjectTask>(
        L"数据结构红黑树与图最短路径手写代码复盘", L"#专业课", 4, L"王道408", 4, 100, true));
}

void StudyRoomManager::seedDefaultHistory() {
    history_.clear();
    std::wstring today = StringUtils::currentDateString();
    history_.push_back({today + L" 14:30", L"深夜考研自习室", L"高数多元微分与二重积分强化刷题", L"#考研数学", 25, 31});
    history_.push_back({today + L" 10:45", L"雨夜静音图书馆", L"2024年英语一阅读理解 Text 1-4 全真限时", L"#考研英语", 50, 60});
    history_.push_back({today + L" 08:30", L"街角早咖自习舱", L"墨墨背考研核心高频词汇 150 个", L"#考研英语", 25, 29});
}

} // namespace FocusFlow
