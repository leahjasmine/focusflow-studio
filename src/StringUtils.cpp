#include "../include/StringUtils.h"
#include <windows.h>
#include <ctime>

namespace FocusFlow {

std::string StringUtils::toUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()),
                                     nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return "";
    std::string out(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), static_cast<int>(wstr.size()),
                        &out[0], needed, nullptr, nullptr);
    return out;
}

std::wstring StringUtils::toWide(const std::string& utf8Str) {
    if (utf8Str.empty()) return L"";
    int needed = MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), static_cast<int>(utf8Str.size()),
                                     nullptr, 0);
    if (needed <= 0) return L"";
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), static_cast<int>(utf8Str.size()),
                        &out[0], needed);
    return out;
}

std::wstring StringUtils::trim(const std::wstring& str) {
    size_t first = 0;
    while (first < str.size() && (str[first] == L' ' || str[first] == L'\t' ||
                                  str[first] == L'\r' || str[first] == L'\n')) {
        ++first;
    }
    if (first == str.size()) return L"";
    size_t last = str.size() - 1;
    while (last > first && (str[last] == L' ' || str[last] == L'\t' ||
                            str[last] == L'\r' || str[last] == L'\n')) {
        --last;
    }
    return str.substr(first, last - first + 1);
}

std::string StringUtils::trimUtf8(const std::string& str) {
    size_t first = 0;
    while (first < str.size() && (str[first] == ' ' || str[first] == '\t' ||
                                  str[first] == '\r' || str[first] == '\n')) {
        ++first;
    }
    if (first == str.size()) return "";
    size_t last = str.size() - 1;
    while (last > first && (str[last] == ' ' || str[last] == '\t' ||
                            str[last] == '\r' || str[last] == '\n')) {
        --last;
    }
    return str.substr(first, last - first + 1);
}

std::string StringUtils::escapeField(const std::wstring& raw) {
    std::string utf8 = toUtf8(raw);
    std::string out;
    out.reserve(utf8.size() + 8);
    for (char c : utf8) {
        if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') continue;
        else if (c == '|') out += "\\p";
        else out += c;
    }
    return out;
}

std::wstring StringUtils::unescapeField(const std::string& escaped) {
    std::string utf8;
    utf8.reserve(escaped.size());
    for (size_t i = 0; i < escaped.size(); ++i) {
        if (escaped[i] == '\\' && i + 1 < escaped.size()) {
            char n = escaped[i + 1];
            if (n == '\\') { utf8 += '\\'; ++i; }
            else if (n == 'n') { utf8 += '\n'; ++i; }
            else if (n == 'p') { utf8 += '|'; ++i; }
            else utf8 += escaped[i];
        } else {
            utf8 += escaped[i];
        }
    }
    return toWide(utf8);
}

std::vector<std::string> StringUtils::split(const std::string& line, char delimiter) {
    std::vector<std::string> tokens;
    std::string cur;
    for (char c : line) {
        if (c == delimiter) {
            tokens.push_back(cur);
            cur.clear();
        } else {
            cur += c;
        }
    }
    tokens.push_back(cur);
    return tokens;
}

std::wstring StringUtils::currentDateTimeString() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t buf[32];
    swprintf(buf, 32, L"%04d-%02d-%02d %02d:%02d",
             st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    return buf;
}

std::wstring StringUtils::currentDateString() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t buf[20];
    swprintf(buf, 20, L"%04d-%02d-%02d", st.wYear, st.wMonth, st.wDay);
    return buf;
}

bool StringUtils::calcDaysUntil(const std::wstring& targetDate, int& daysOut, std::string& errOut) {
    if (targetDate.size() != 10 || targetDate[4] != L'-' || targetDate[7] != L'-') {
        errOut = "目标日期格式必须严格为 YYYY-MM-DD（例如 2026-12-20）";
        return false;
    }
    const int dpos[] = {0, 1, 2, 3, 5, 6, 8, 9};
    for (int p : dpos) {
        if (targetDate[static_cast<size_t>(p)] < L'0' || targetDate[static_cast<size_t>(p)] > L'9') {
            errOut = "目标日期包含非数字字符，请输入 YYYY-MM-DD 格式";
            return false;
        }
    }

    int y = std::stoi(targetDate.substr(0, 4));
    int m = std::stoi(targetDate.substr(5, 2));
    int d = std::stoi(targetDate.substr(8, 2));

    if (y < 2024 || y > 2035) {
        errOut = "考研目标年份超出合理范围（2024~2035）";
        return false;
    }
    if (m < 1 || m > 12) {
        errOut = "月份数值越界（01~12）";
        return false;
    }
    int mdays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0)) mdays[1] = 29;
    if (d < 1 || d > mdays[m - 1]) {
        errOut = "该月份不存在此日期（天数越界）";
        return false;
    }

    SYSTEMTIME nowSt;
    GetLocalTime(&nowSt);

    std::tm targetTm = {};
    targetTm.tm_year = y - 1900;
    targetTm.tm_mon  = m - 1;
    targetTm.tm_mday = d;
    targetTm.tm_hour = 12;

    std::tm todayTm = {};
    todayTm.tm_year = nowSt.wYear - 1900;
    todayTm.tm_mon  = nowSt.wMonth - 1;
    todayTm.tm_mday = nowSt.wDay;
    todayTm.tm_hour = 12;

    std::time_t tTarget = std::mktime(&targetTm);
    std::time_t tToday  = std::mktime(&todayTm);
    if (tTarget == -1 || tToday == -1) {
        daysOut = 0;
        return true;
    }

    double diffSec = std::difftime(tTarget, tToday);
    daysOut = static_cast<int>(diffSec / 86400.0);
    if (daysOut < 0) daysOut = 0;
    return true;
}

} // namespace FocusFlow
