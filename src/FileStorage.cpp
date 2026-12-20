#include "../include/FileStorage.h"
#include "../include/Exceptions.h"
#include "../include/StringUtils.h"
#include <windows.h>
#include <fstream>

namespace FocusFlow {

namespace {

// Windows MSVC 的 fstream(const char*) 默认按系统 ANSI(GBK) 解码路径，
// 当 exe 放在包含中文的目录（如 D:\桌面\）时必须传入 UTF-16 宽字符路径！
std::ofstream openOutFile(const std::string& utf8Path, std::ios_base::openmode mode) {
#ifdef _MSC_VER
    return std::ofstream(StringUtils::toWide(utf8Path).c_str(), mode);
#else
    return std::ofstream(utf8Path.c_str(), mode);
#endif
}

std::ifstream openInFile(const std::string& utf8Path, std::ios_base::openmode mode) {
#ifdef _MSC_VER
    return std::ifstream(StringUtils::toWide(utf8Path).c_str(), mode);
#else
    return std::ifstream(utf8Path.c_str(), mode);
#endif
}

} // namespace

bool FileStorage::fileExists(const std::string& path) {
    std::wstring wp = StringUtils::toWide(path);
    DWORD attr = GetFileAttributesW(wp.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}

void FileStorage::ensureParentDir(const std::string& path) {
    size_t pos = path.find_last_of("\\/");
    if (pos != std::string::npos) {
        std::string dir = path.substr(0, pos);
        if (!dir.empty()) {
            CreateDirectoryW(StringUtils::toWide(dir).c_str(), nullptr);
        }
    }
}

void FileStorage::saveTasks(const std::string& path,
                            const std::vector<std::unique_ptr<StudyTask>>& tasks) {
    ensureParentDir(path);
    std::ofstream fout = openOutFile(path, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!fout.is_open()) {
        throw FileStorageException("无法打开任务存档文件进行写入: " + path);
    }

    fout << "# FOCUSFLOW_TASKS_V1\n";
    for (const auto& t : tasks) {
        if (!t) continue;
        // Kind|ID|Title|SubjectTag|TargetPomos|CompletedPomos|TotalMins|Finished|Extra
        fout << static_cast<int>(t->getKind()) << "|"
             << t->getId() << "|"
             << StringUtils::escapeField(t->getTitle()) << "|"
             << StringUtils::escapeField(t->getSubjectTag()) << "|"
             << t->getTargetPomodoros() << "|"
             << t->getCompletedPomodoros() << "|"
             << t->getTotalMinutes() << "|"
             << (t->isFinished() ? 1 : 0) << "|"
             << t->serializeExtra() << "\n";
    }
    if (fout.fail()) {
        throw FileStorageException("写入任务文件流时发生磁盘 I/O 异常: " + path);
    }
}

std::vector<std::unique_ptr<StudyTask>> FileStorage::loadTasks(const std::string& path) {
    std::ifstream fin = openInFile(path, std::ios::in | std::ios::binary);
    if (!fin.is_open()) {
        throw FileStorageException("无法打开学习任务数据文件（文件不存在或路径错误）: " + path);
    }

    std::vector<std::unique_ptr<StudyTask>> list;
    std::string line;
    int lineNo = 0;

    while (std::getline(fin, line)) {
        ++lineNo;
        std::string trimmed = StringUtils::trimUtf8(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        auto cols = StringUtils::split(trimmed, '|');
        if (cols.size() < 9) {
            throw FileStorageException("任务存档第 " + std::to_string(lineNo) + " 行格式损坏（列数不足 9 列）");
        }

        try {
            int kind       = std::stoi(cols[0]);
            int id         = std::stoi(cols[1]);
            std::wstring title = StringUtils::unescapeField(cols[2]);
            std::wstring tag   = StringUtils::unescapeField(cols[3]);
            int targetP    = std::stoi(cols[4]);
            int doneP      = std::stoi(cols[5]);
            int mins       = std::stoi(cols[6]);
            bool finFlag   = (cols[7] == "1");

            std::unique_ptr<StudyTask> ptr;
            if (kind == static_cast<int>(TaskKind::ExamSubject)) {
                ptr = std::make_unique<ExamSubjectTask>(
                    title, tag, targetP, StringUtils::unescapeField(cols[8]), doneP, mins, finFlag);
            } else if (kind == static_cast<int>(TaskKind::DailyHabit)) {
                ptr = std::make_unique<DailyHabitTask>(
                    title, tag, targetP, std::stoi(cols[8]), doneP, mins, finFlag);
            } else if (kind == static_cast<int>(TaskKind::MockPaper)) {
                ptr = std::make_unique<MockPaperTask>(
                    title, tag, targetP, std::stoi(cols[8]), doneP, mins, finFlag);
            } else {
                throw FileStorageException("任务存档第 " + std::to_string(lineNo) + " 行存在未知任务类型编号");
            }

            ptr->assignPersistedId(id);
            list.push_back(std::move(ptr));
        } catch (const FocusException&) {
            throw;
        } catch (const std::exception& ex) {
            throw FileStorageException("解析任务存档第 " + std::to_string(lineNo) + " 行数值异常: " + ex.what());
        }
    }
    return list;
}

void FileStorage::saveHistory(const std::string& path,
                              const std::vector<FocusSessionRecord>& records) {
    ensureParentDir(path);
    std::ofstream fout = openOutFile(path, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!fout.is_open()) {
        throw FileStorageException("无法写入专注打卡历史文件: " + path);
    }

    fout << "# FOCUSFLOW_HISTORY_V1\n";
    for (const auto& r : records) {
        fout << StringUtils::escapeField(r.finishedAt) << "|"
             << StringUtils::escapeField(r.sceneName) << "|"
             << StringUtils::escapeField(r.taskTitle) << "|"
             << StringUtils::escapeField(r.subjectTag) << "|"
             << r.durationMinutes << "|"
             << r.earnedPoints << "\n";
    }
}

std::vector<FocusSessionRecord> FileStorage::loadHistory(const std::string& path) {
    std::ifstream fin = openInFile(path, std::ios::in | std::ios::binary);
    if (!fin.is_open()) {
        throw FileStorageException("无法打开专注历史流水文件: " + path);
    }

    std::vector<FocusSessionRecord> records;
    std::string line;
    while (std::getline(fin, line)) {
        std::string trimmed = StringUtils::trimUtf8(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        auto cols = StringUtils::split(trimmed, '|');
        if (cols.size() < 6) continue;

        FocusSessionRecord rec;
        rec.finishedAt      = StringUtils::unescapeField(cols[0]);
        rec.sceneName       = StringUtils::unescapeField(cols[1]);
        rec.taskTitle       = StringUtils::unescapeField(cols[2]);
        rec.subjectTag      = StringUtils::unescapeField(cols[3]);
        rec.durationMinutes = std::stoi(cols[4]);
        rec.earnedPoints    = std::stoi(cols[5]);
        records.push_back(rec);
    }
    return records;
}

void FileStorage::saveConfig(const std::string& path, const UserRoomConfig& cfg) {
    ensureParentDir(path);
    std::ofstream fout = openOutFile(path, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!fout.is_open()) return;

    fout << cfg.activeSceneIndex << "|"
         << cfg.defaultFocusMinutes << "|"
         << cfg.totalFocusPoints << "|"
         << cfg.totalPomodoroCount << "|"
         << StringUtils::escapeField(cfg.examDate) << "\n";
}

UserRoomConfig FileStorage::loadConfig(const std::string& path) {
    UserRoomConfig cfg;
    std::ifstream fin = openInFile(path, std::ios::in | std::ios::binary);
    if (!fin.is_open()) return cfg;

    std::string line;
    if (std::getline(fin, line)) {
        auto cols = StringUtils::split(StringUtils::trimUtf8(line), '|');
        if (cols.size() >= 5) {
            try {
                cfg.activeSceneIndex    = std::stoi(cols[0]);
                cfg.defaultFocusMinutes = std::stoi(cols[1]);
                cfg.totalFocusPoints    = std::stoi(cols[2]);
                cfg.totalPomodoroCount  = std::stoi(cols[3]);
                cfg.examDate            = StringUtils::unescapeField(cols[4]);
            } catch (...) {}
        }
    }
    return cfg;
}

void FileStorage::savePlaylist(const std::string& path,
                               const std::vector<MusicTrack>& tracks) {
    ensureParentDir(path);
    std::ofstream fout = openOutFile(path, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!fout.is_open()) return;

    fout << "# FOCUSFLOW_PLAYLIST_V1\n";
    for (const auto& tr : tracks) {
        fout << tr.builtinPreset << "|"
             << StringUtils::escapeField(tr.title) << "|"
             << StringUtils::escapeField(tr.subtitle) << "|"
             << StringUtils::escapeField(tr.filePath) << "\n";
    }
}

std::vector<MusicTrack> FileStorage::loadPlaylist(const std::string& path) {
    std::vector<MusicTrack> list;
    std::ifstream fin = openInFile(path, std::ios::in | std::ios::binary);
    if (!fin.is_open()) return list;

    std::string line;
    while (std::getline(fin, line)) {
        std::string trimmed = StringUtils::trimUtf8(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        auto cols = StringUtils::split(trimmed, '|');
        if (cols.size() < 4) continue;
        try {
            MusicTrack tr;
            tr.builtinPreset = std::stoi(cols[0]);
            tr.title         = StringUtils::unescapeField(cols[1]);
            tr.subtitle      = StringUtils::unescapeField(cols[2]);
            tr.filePath      = StringUtils::unescapeField(cols[3]);
            // 本地音频文件若已被用户移走则自动跳过无效项，防止启动报错
            if (!tr.filePath.empty() && !fileExists(StringUtils::toUtf8(tr.filePath))) {
                continue;
            }
            list.push_back(tr);
        } catch (...) {}
    }
    return list;
}

static std::string csvCell(const std::wstring& s) {
    std::string u = StringUtils::toUtf8(s);
    std::string res = "\"";
    for (char c : u) {
        if (c == '"') res += "\"\"";
        else if (c != '\r') res += c;
    }
    res += "\"";
    return res;
}

void FileStorage::exportReportCsv(const std::string& csvPath,
                                  const std::vector<std::unique_ptr<StudyTask>>& tasks,
                                  const std::vector<FocusSessionRecord>& records) {
    ensureParentDir(csvPath);
    std::ofstream fout = openOutFile(csvPath, std::ios::out | std::ios::trunc | std::ios::binary);
    if (!fout.is_open()) {
        throw FileStorageException("无法创建或导出 CSV 考研专注报表（可能被 Excel 占用）: " + csvPath);
    }

    const unsigned char bom[] = {0xEF, 0xBB, 0xBF};
    fout.write(reinterpret_cast<const char*>(bom), 3);

    int totalMinutes = 0;
    int totalPoints  = 0;
    int mathMins = 0, engMins = 0, polMins = 0, proMins = 0;
    for (const auto& r : records) {
        totalMinutes += r.durationMinutes;
        totalPoints  += r.earnedPoints;
        if (r.subjectTag.find(L"数学") != std::wstring::npos) mathMins += r.durationMinutes;
        else if (r.subjectTag.find(L"英语") != std::wstring::npos) engMins += r.durationMinutes;
        else if (r.subjectTag.find(L"政治") != std::wstring::npos) polMins += r.durationMinutes;
        else if (r.subjectTag.find(L"专业") != std::wstring::npos) proMins += r.durationMinutes;
    }
    int finishedTasks = 0;
    for (const auto& t : tasks) {
        if (t && t->isFinished()) ++finishedTasks;
    }

    fout << "【零、考研专注总览汇总】\r\n";
    fout << "报表生成时间,累计专注总分钟,折合小时分钟,累计打卡轮次,累计专注积分,已完成任务数/总任务数,数学累计(分),英语累计(分),政治累计(分),专业课累计(分)\r\n";
    std::wstring hmStr = std::to_wstring(totalMinutes / 60) + L"小时" + std::to_wstring(totalMinutes % 60) + L"分";
    std::wstring taskRatio = std::to_wstring(finishedTasks) + L"/" + std::to_wstring(tasks.size());
    fout << csvCell(StringUtils::currentDateTimeString()) << ","
         << totalMinutes << ","
         << csvCell(hmStr) << ","
         << records.size() << ","
         << totalPoints << ","
         << csvCell(taskRatio) << ","
         << mathMins << ","
         << engMins << ","
         << polMins << ","
         << proMins << "\r\n\r\n";

    fout << "【一、考研学习任务进度清单】\r\n";
    fout << "任务ID,任务类型,科目#标签,任务内容,已完成番茄,目标番茄,累计分钟,状态,多态进度摘要\r\n";
    for (const auto& t : tasks) {
        if (!t) continue;
        fout << t->getId() << ","
             << csvCell(t->getKindName()) << ","
             << csvCell(t->getSubjectTag()) << ","
             << csvCell(t->getTitle()) << ","
             << t->getCompletedPomodoros() << ","
             << t->getTargetPomodoros() << ","
             << t->getTotalMinutes() << ","
             << csvCell(t->isFinished() ? L"已完成" : L"进行中") << ","
             << csvCell(t->getProgressSummary()) << "\r\n";
    }

    fout << "\r\n【二、番茄钟专注打卡历史流水】\r\n";
    fout << "打卡完成时间,自习室场景,专注科目,专注任务,时长(分钟),场景加成能量分\r\n";
    for (const auto& r : records) {
        fout << csvCell(r.finishedAt) << ","
             << csvCell(r.sceneName) << ","
             << csvCell(r.subjectTag) << ","
             << csvCell(r.taskTitle) << ","
             << r.durationMinutes << ","
             << r.earnedPoints << "\r\n";
    }
}

} // namespace FocusFlow
