#include "fittrack/date_utils.hpp"

#include <cmath>
#include <cstdio>
#include <ctime>

namespace fittrack::date {
namespace {

bool parse(const std::string& s, std::tm& tm) {
    int y = 0, m = 0, d = 0;
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    if (std::sscanf(s.c_str(), "%d-%d-%d", &y, &m, &d) != 3) return false;
    tm = {};
    tm.tm_year = y - 1900;
    tm.tm_mon = m - 1;
    tm.tm_mday = d;
    tm.tm_hour = 12;
    tm.tm_isdst = -1;
    std::tm copy = tm;
    if (std::mktime(&copy) == static_cast<std::time_t>(-1)) return false;
    // 31 Şubat gibi taşan tarihleri reddet
    return copy.tm_year == tm.tm_year && copy.tm_mon == tm.tm_mon && copy.tm_mday == tm.tm_mday;
}

std::string format(const std::tm& tm) {
    char buf[16];
    std::strftime(buf, sizeof buf, "%Y-%m-%d", &tm);
    return buf;
}

}  // namespace

std::string today() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    return format(tm);
}

bool isValid(const std::string& iso) {
    std::tm tm;
    return parse(iso, tm);
}

std::string addDays(const std::string& iso, int days) {
    std::tm tm;
    if (!parse(iso, tm)) return iso;
    tm.tm_mday += days;
    std::mktime(&tm);
    return format(tm);
}

int daysBetween(const std::string& from, const std::string& to) {
    std::tm a, b;
    if (!parse(from, a) || !parse(to, b)) return 0;
    const double secs = std::difftime(std::mktime(&b), std::mktime(&a));
    return static_cast<int>(std::lround(secs / 86400.0));
}

}  // namespace fittrack::date
