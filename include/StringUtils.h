#ifndef FOCUSFLOW_STRING_UTILS_H
#define FOCUSFLOW_STRING_UTILS_H

#include <string>
#include <vector>

namespace FocusFlow {

class StringUtils {
public:
    static std::string toUtf8(const std::wstring& wstr);
    static std::wstring toWide(const std::string& utf8Str);

    static std::wstring trim(const std::wstring& str);
    static std::string trimUtf8(const std::string& str);

    static std::string escapeField(const std::wstring& raw);
    static std::wstring unescapeField(const std::string& escaped);
    static std::vector<std::string> split(const std::string& line, char delimiter);

    // 获取当前本地时间字符串 "YYYY-MM-DD HH:MM" 与日期 "YYYY-MM-DD"
    static std::wstring currentDateTimeString();
    static std::wstring currentDateString();

    // 校验目标日期 "YYYY-MM-DD" 并计算距离今天剩余天数（非法格式返回 false）
    static bool calcDaysUntil(const std::wstring& targetDate, int& daysOut, std::string& errOut);
};

} // namespace FocusFlow

#endif // FOCUSFLOW_STRING_UTILS_H
