#pragma once
// ISO tarih (YYYY-AA-GG) yardımcıları.
#include <string>

namespace fittrack::date {

std::string today();
bool isValid(const std::string& iso);
std::string addDays(const std::string& iso, int days);
// (to - from) gün farkı
int daysBetween(const std::string& from, const std::string& to);

}  // namespace fittrack::date
