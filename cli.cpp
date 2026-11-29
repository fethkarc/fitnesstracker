#include "fittrack/cli.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

#include "fittrack/calculator.hpp"
#include "fittrack/database.hpp"
#include "fittrack/date_utils.hpp"
#include "fittrack/planner.hpp"
#include "fittrack/util.hpp"

namespace fittrack {
namespace {

using util::fmt;
bool g_eof = false;  // stdin kapandıysa menüden temiz çıkmak için

// ---------- Girdi yardımcıları ----------

std::string prompt(const std::string& msg) {
    std::cout << msg << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) { g_eof = true; return ""; }
    return util::trim(line);
}

bool isNumber(const std::string& s) {
    return !s.empty() && s.size() <= 9 && std::all_of(s.begin(), s.end(), [](unsigned char c) { return std::isdigit(c); });
}

std::optional<int> askInt(const std::string& msg, int lo, int hi) {
    while (true) {
        const std::string in = prompt(msg);
        if (g_eof) return std::nullopt;
        if (isNumber(in)) {
            const long v = std::stol(in);
            if (v >= lo && v <= hi) return static_cast<int>(v);
        }
        std::cout << "  ⚠ " << lo << " ile " << hi << " arasında bir tam sayı gir.\n";
    }
}

std::optional<double> askDouble(const std::string& msg, double lo, double hi) {
    while (true) {
        std::string in = prompt(msg);
        if (g_eof) return std::nullopt;
        std::replace(in.begin(), in.end(), ',', '.');
        double v = 0;
        if (util::toDouble(in, v) && v >= lo && v <= hi) return v;
        std::cout << "  ⚠ " << fmt(lo, 0) << " ile " << fmt(hi, 0) << " arasında bir sayı gir.\n";
    }
}

std::optional<std::string> askDate(const std::string& label) {
    while (true) {
        const std::string in = prompt(label + " (YYYY-AA-GG, boş = bugün): ");
        if (g_eof) return std::nullopt;
        if (in.empty()) return date::today();
        if (date::isValid(in)) return in;
        std::cout << "  ⚠ Geçersiz tarih. Örnek: 2026-11-29\n";
    }
}

std::optional<int> askOption(const std::string& title, const std::vector<std::string>& opts) {
    std::cout << "\n" << title << "\n";
    for (size_t i = 0; i < opts.size(); ++i) std::cout << "  " << i + 1 << ". " << opts[i] << "\n";
    auto v = askInt("Seçim: ", 1, static_cast<int>(opts.size()));
    if (!v) return std::nullopt;
    return *v - 1;
}

// Numara ile seç ya da yazarak filtrele. 0 = iptal.
std::optional<size_t> pickFromList(const std::string& title, const std::vector<std::string>& labels) {
    std::vector<size_t> view(labels.size());
    std::iota(view.begin(), view.end(), 0);
    while (true) {
        std::cout << "\n" << title << "\n";
        for (size_t i = 0; i < view.size(); ++i) std::cout << std::setw(3) << i + 1 << ". " << labels[view[i]] << "\n";
        const std::string in = prompt("Numara seç, yazarak ara, boş = tüm liste (0 = iptal): ");
        if (g_eof || in == "0") return std::nullopt;
        if (in.empty()) { view.resize(labels.size()); std::iota(view.begin(), view.end(), 0); continue; }
        if (isNumber(in)) {
            const long n = std::stol(in);
            if (n >= 1 && n <= static_cast<long>(view.size())) return view[static_cast<size_t>(n - 1)];
            std::cout << "  ⚠ Geçersiz numara.\n";
            continue;
        }
        const std::string needle = util::lowerAscii(in);
        std::vector<size_t> found;
        for (size_t i = 0; i < labels.size(); ++i)
            if (util::lowerAscii(labels[i]).find(needle) != std::string::npos) found.push_back(i);
        if (found.empty()) {
            std::cout << "  ⚠ Eşleşme yok.\n";
            std::iota(view.begin(), view.end(), 0);
            view.resize(labels.size());
        } else {
            view = std::move(found);
        }
    }
}

// ---------- Çıktı yardımcıları ----------

std::string bar(double v, double max, int width = 20) {
    if (max <= 0) return "";
    const double r = std::clamp(v / max, 0.0, 1.0);
    const int f = static_cast<int>(std::lround(r * width));
    return "[" + std::string(static_cast<size_t>(f), '#') + std::string(static_cast<size_t>(width - f), '.') + "]";
}

void row(const std::string& label, double value, double target, const std::string& unit) {
    std::cout << "  " << label << ": " << fmt(value, 0);
    if (target > 0) std::cout << " / " << fmt(target, 0) << " " << unit << "  " << bar(value, target);
    else std::cout << " " << unit;
    std::cout << "\n";
}

void persist(const Tracker& t, const Storage& s) {
    if (!s.save(t.data())) std::cout << "  ⚠ Veriler kaydedilemedi: " << s.dir().string() << "\n";
}

bool requireProfile(const Tracker& t) {
    if (t.profile()) return true;
    std::cout << "\n  ⚠ Önce profilini oluştur (menü 1).\n";
    return false;
}

// ---------- Akışlar ----------

void profileFlow(Tracker& t, const Storage& s) {
    Profile p = t.profile() ? *t.profile() : Profile{};
    std::cout << "\n--- Profil ---\n";
    const std::string name = prompt("Adın" + std::string(t.profile() ? " (boş = değiştirme)" : "") + ": ");
    if (g_eof) return;
    if (!name.empty()) p.name = util::sanitize(name);

    auto age = askInt("Yaş: ", 10, 100); if (!age) return;
    auto sex = askOption("Cinsiyet", {"Erkek", "Kadın"}); if (!sex) return;
    auto h = askDouble("Boy (cm): ", 120, 230); if (!h) return;
    auto w = askDouble("Kilo (kg): ", 30, 300); if (!w) return;
    auto act = askOption("Aktivite seviyesi",
                         {label(ActivityLevel::Sedentary), label(ActivityLevel::Light), label(ActivityLevel::Moderate),
                          label(ActivityLevel::Active), label(ActivityLevel::VeryActive)});
    if (!act) return;
    auto goal = askOption("Hedef", {label(Goal::Lose), label(Goal::Maintain), label(Goal::Gain)});
    if (!goal) return;

    p.age = *age;
    p.sex = static_cast<Sex>(*sex);
    p.heightCm = *h;
    p.weightKg = *w;
    p.activity = static_cast<ActivityLevel>(*act);
    p.goal = static_cast<Goal>(*goal);
    p.targetWeightKg = p.weightKg;
    if (p.goal != Goal::Maintain) {
        auto tw = askDouble("Hedef kilo (kg): ", 30, 300);
        if (!tw) return;
        p.targetWeightKg = *tw;
    }
    t.setProfile(p);
    persist(t, s);
    std::cout << "  ✔ Profil kaydedildi.\n";
}

void metricsFlow(const Tracker& t) {
    if (!requireProfile(t)) return;
    const Profile& p = *t.profile();
    const double b = calc::bmi(p.weightKg, p.heightCm);
    const double target = calc::dailyCalorieTarget(p);
    const auto m = calc::macroTargets(p, target);
    std::cout << "\n=== Vücut Metrikleri (" << p.name << ") ===\n"
              << "  BMI            : " << fmt(b) << " (" << calc::bmiCategory(b) << ")\n"
              << "  BMR            : " << fmt(calc::bmr(p), 0) << " kcal/gün\n"
              << "  TDEE (bakım)   : " << fmt(calc::tdee(p), 0) << " kcal/gün\n"
              << "  Hedef kalori   : " << fmt(target, 0) << " kcal/gün (" << label(p.goal) << ")\n"
              << "  Makrolar       : P " << fmt(m.protein, 0) << " g | K " << fmt(m.carb, 0) << " g | Y " << fmt(m.fat, 0) << " g\n"
              << "  Su hedefi      : " << fmt(calc::idealWaterMl(p.weightKg), 0) << " ml/gün\n";
}

void workoutFlow(Tracker& t, const Storage& s) {
    auto kind = askOption("Antrenman türü", {"Kuvvet (set / tekrar / ağırlık)", "Kardiyo (süre)"});
    if (!kind) return;
    const bool strength = (*kind == 0);

    std::vector<const Exercise*> list;
    std::vector<std::string> labels;
    for (const auto& ex : db::exercises())
        if (ex.strength == strength) { list.push_back(&ex); labels.push_back(ex.name + " (" + ex.muscleGroup + ")"); }
    auto idx = pickFromList("Egzersiz seç", labels);
    if (!idx) return;
    const Exercise& ex = *list[*idx];
    auto d = askDate("Tarih");
    if (!d) return;

    if (strength) {
        auto sets = askInt("Set sayısı: ", 1, 30); if (!sets) return;
        auto reps = askInt("Tekrar (set başına): ", 1, 200); if (!reps) return;
        auto kg = askDouble("Ağırlık kg (vücut ağırlığı için 0): ", 0, 600); if (!kg) return;
        const double prev = t.bestOneRm(ex.name);
        const auto e = t.logStrength(*d, ex, *sets, *reps, *kg);
        std::cout << "  ✔ " << ex.name << ": " << *sets << " x " << *reps;
        if (*kg > 0) std::cout << " @ " << fmt(*kg) << " kg";
        std::cout << "  (~" << fmt(e.calories, 0) << " kcal)\n";
        if (*kg > 0) {
            const double rm = calc::oneRepMax(*kg, *reps);
            std::cout << "  Tahmini 1RM: " << fmt(rm) << " kg\n";
            if (prev > 0 && rm > prev) std::cout << "  🏆 Yeni kişisel rekor!\n";
        }
    } else {
        auto min = askInt("Süre (dakika): ", 1, 600); if (!min) return;
        const auto e = t.logCardio(*d, ex, *min);
        std::cout << "  ✔ " << ex.name << ": " << *min << " dk  (~" << fmt(e.calories, 0) << " kcal)\n";
    }
    persist(t, s);
}

void mealFlow(Tracker& t, const Storage& s) {
    auto meal = askOption("Öğün", {"Kahvaltı", "Öğle yemeği", "Akşam yemeği", "Atıştırmalık"});
    if (!meal) return;
    static const char* kMeals[] = {"Kahvaltı", "Öğle yemeği", "Akşam yemeği", "Atıştırmalık"};

    auto src = askOption("Besin kaynağı", {"Listeden seç", "Manuel gir (100 g değerleri)"});
    if (!src) return;

    Food food{};
    if (*src == 0) {
        std::vector<std::string> labels;
        for (const auto& f : db::foods()) labels.push_back(f.name + " — " + fmt(f.kcal, 0) + " kcal/100g");
        auto idx = pickFromList("Besin seç", labels);
        if (!idx) return;
        food = db::foods()[*idx];
    } else {
        food.name = util::sanitize(prompt("Besin adı: "));
        if (g_eof) return;
        if (food.name.empty()) food.name = "Özel besin";
        auto k = askDouble("Kalori (100 g): ", 0, 1000); if (!k) return;
        auto p = askDouble("Protein g (100 g): ", 0, 100); if (!p) return;
        auto c = askDouble("Karbonhidrat g (100 g): ", 0, 100); if (!c) return;
        auto f = askDouble("Yağ g (100 g): ", 0, 100); if (!f) return;
        food.kcal = *k; food.protein = *p; food.carb = *c; food.fat = *f;
    }
    auto grams = askDouble("Miktar (gram): ", 1, 5000); if (!grams) return;
    auto d = askDate("Tarih"); if (!d) return;

    const auto e = t.logMeal(*d, kMeals[*meal], food, *grams);
    std::cout << "  ✔ " << e.food << " " << fmt(e.grams, 0) << " g → " << fmt(e.kcal, 0) << " kcal | P " << fmt(e.protein)
              << " | K " << fmt(e.carb) << " | Y " << fmt(e.fat) << "\n";
    persist(t, s);
}

void waterFlow(Tracker& t, const Storage& s) {
    auto o = askOption("Su miktarı", {"200 ml (bardak)", "330 ml (küçük şişe)", "500 ml (şişe)", "Özel miktar"});
    if (!o) return;
    int ml = 0;
    if (*o == 0) ml = 200; else if (*o == 1) ml = 330; else if (*o == 2) ml = 500;
    else { auto v = askInt("Miktar (ml): ", 1, 5000); if (!v) return; ml = *v; }
    auto d = askDate("Tarih"); if (!d) return;
    t.addWater(*d, ml);
    std::cout << "  ✔ " << ml << " ml su eklendi. Bugünkü toplam: " << t.summary(*d).waterMl << " ml\n";
    persist(t, s);
}

void weightFlow(Tracker& t, const Storage& s) {
    auto kg = askDouble("Kilo (kg): ", 30, 300); if (!kg) return;
    auto d = askDate("Tarih"); if (!d) return;
    t.logWeight(*d, *kg);
    std::cout << "  ✔ " << fmt(*kg, 1) << " kg kaydedildi.\n";
    persist(t, s);
}

void summaryFlow(const Tracker& t) {
    auto d = askDate("Tarih");
    if (!d) return;
    const DailySummary s = t.summary(*d);
    std::cout << "\n=== Günlük Özet: " << *d << " ===\n";
    if (const Profile* p = t.profile()) {
        const double target = calc::dailyCalorieTarget(*p);
        const auto m = calc::macroTargets(*p, target);
        row("Kalori   ", s.kcalIn, target, "kcal");
        row("Protein  ", s.protein, m.protein, "g");
        row("Karbonh. ", s.carb, m.carb, "g");
        row("Yağ      ", s.fat, m.fat, "g");
        row("Su       ", s.waterMl, calc::idealWaterMl(p->weightKg), "ml");
    } else {
        row("Kalori   ", s.kcalIn, 0, "kcal");
        row("Protein  ", s.protein, 0, "g");
        row("Karbonh. ", s.carb, 0, "g");
        row("Yağ      ", s.fat, 0, "g");
        row("Su       ", s.waterMl, 0, "ml");
    }
    std::cout << "  Antrenman : " << s.workoutCount << " kayıt, yakılan ~" << fmt(s.kcalOut, 0) << " kcal\n"
              << "  Net kalori: " << fmt(s.kcalIn - s.kcalOut, 0) << " kcal (alım - antrenman)\n";
}

void weeklyFlow(const Tracker& t) {
    const std::string today = date::today();
    const WeeklyReport r = t.weeklyReport(today);
    std::cout << "\n=== Haftalık Rapor (son 7 gün, bugün dahil) ===\n"
              << "  Tarih        Alım   Yakım   Su(ml)  Antr.\n";
    for (const auto& d : r.days)
        std::cout << "  " << d.date << std::setw(7) << fmt(d.kcalIn, 0) << std::setw(8) << fmt(d.kcalOut, 0)
                  << std::setw(8) << d.waterMl << std::setw(6) << d.workoutCount << "\n";
    std::cout << "\n  Ortalama alım   : " << fmt(r.avgKcalIn, 0) << " kcal (öğün girilen günler)\n"
              << "  Toplam yakım    : " << fmt(r.totalKcalOut, 0) << " kcal\n"
              << "  Aktif gün       : " << r.activeDays << " / 7   |   Toplam antrenman kaydı: " << r.totalWorkouts << "\n"
              << "  Seri            : " << t.currentStreak(today) << " gün\n";
    if (!r.setsByMuscle.empty()) {
        std::cout << "  Kas grubu setleri:";
        for (const auto& kv : r.setsByMuscle) std::cout << "  " << kv.first << " " << kv.second;
        std::cout << "\n";
    }
}

void planFlow() {
    auto goal = askOption("Program hedefi", {label(Goal::Lose), label(Goal::Maintain), label(Goal::Gain)});
    if (!goal) return;
    auto level = askOption("Seviye", {label(Level::Beginner), label(Level::Intermediate), label(Level::Advanced)});
    if (!level) return;
    auto days = askInt("Haftada kaç gün antrenman (2-6): ", 2, 6);
    if (!days) return;

    const auto plan = generatePlan(static_cast<Goal>(*goal), static_cast<Level>(*level), *days);
    std::cout << "\n=== Haftalık Program ===\n";
    for (const auto& day : plan) {
        std::cout << "\n" << day.title << "\n";
        for (const auto& e : day.exercises) std::cout << "  - " << e.name << ": " << e.sets << " x " << e.reps << "\n";
    }
    std::cout << "\nİpucu: Her antrenmanın başında 5-10 dk ısın, setler arası 60-120 sn dinlen.\n";
}

void recordsFlow(const Tracker& t) {
    const auto prs = t.personalRecords();
    std::cout << "\n=== Kişisel Rekorlar (tahmini 1RM) ===\n";
    if (prs.empty()) std::cout << "  Henüz ağırlıklı kuvvet kaydı yok.\n";
    for (const auto& r : prs)
        std::cout << "  " << r.exercise << ": " << fmt(r.oneRm) << " kg  (" << fmt(r.weightKg) << " kg x " << r.reps << ", " << r.date << ")\n";
    std::cout << "\n  Güncel antrenman serisi: " << t.currentStreak(date::today()) << " gün\n";
}

void progressFlow(const Tracker& t) {
    const auto& w = t.data().weights;
    std::cout << "\n=== Kilo İlerlemesi ===\n";
    if (w.empty()) { std::cout << "  Henüz kilo kaydı yok.\n"; return; }
    const size_t from = w.size() > 10 ? w.size() - 10 : 0;
    for (size_t i = from; i < w.size(); ++i) {
        std::cout << "  " << w[i].date << "  " << fmt(w[i].kg, 1) << " kg";
        if (i > 0) {
            const double diff = w[i].kg - w[i - 1].kg;
            std::cout << "  (" << (diff >= 0 ? "+" : "") << fmt(diff, 1) << ")";
        }
        std::cout << "\n";
    }
    const std::string today = date::today();
    if (auto c = t.weightChange(today, 30)) std::cout << "  Son 30 gün değişim: " << (*c >= 0 ? "+" : "") << fmt(*c, 1) << " kg\n";
    if (const Profile* p = t.profile()) {
        if (auto g = t.goalProgress())
            std::cout << "  Hedef (" << fmt(p->targetWeightKg, 1) << " kg) ilerleme: %" << fmt(*g, 0) << " " << bar(*g, 100) << "\n";
    }
}

void undoFlow(Tracker& t, const Storage& s) {
    auto o = askOption("Neyi geri alalım?", {"Son antrenman kaydı", "Son öğün kaydı"});
    if (!o) return;
    const bool ok = (*o == 0) ? t.removeLastWorkout() : t.removeLastMeal();
    std::cout << (ok ? "  ✔ Son kayıt silindi.\n" : "  ⚠ Silinecek kayıt yok.\n");
    if (ok) persist(t, s);
}

}  // namespace

int runCli(Tracker& t, const Storage& s) {
    std::cout << "\n===============================\n"
              << "   FitTrack – Fitness Takipçisi\n"
              << "===============================\n";
    if (t.profile()) std::cout << "Hoş geldin, " << t.profile()->name << "!\n";
    else std::cout << "İlk adım: Profilini oluştur (1).\n";

    while (!g_eof) {
        std::cout << "\n--- Ana Menü ---\n"
                  << " 1. Profil oluştur / güncelle\n"
                  << " 2. Antrenman kaydet\n"
                  << " 3. Öğün ekle\n"
                  << " 4. Su ekle\n"
                  << " 5. Kilo kaydet\n"
                  << " 6. Günlük özet\n"
                  << " 7. Haftalık rapor\n"
                  << " 8. Antrenman programı oluştur\n"
                  << " 9. Kişisel rekorlar ve seri\n"
                  << "10. Kilo ilerlemesi\n"
                  << "11. Vücut metrikleri (BMI / BMR / TDEE)\n"
                  << "12. Son kaydı geri al\n"
                  << " 0. Çıkış\n";
        auto c = askInt("Seçim: ", 0, 12);
        if (!c) break;
        switch (*c) {
            case 0: std::cout << "Görüşürüz, formunu koru! 💪\n"; return 0;
            case 1: profileFlow(t, s); break;
            case 2: workoutFlow(t, s); break;
            case 3: mealFlow(t, s); break;
            case 4: waterFlow(t, s); break;
            case 5: weightFlow(t, s); break;
            case 6: summaryFlow(t); break;
            case 7: weeklyFlow(t); break;
            case 8: planFlow(); break;
            case 9: recordsFlow(t); break;
            case 10: progressFlow(t); break;
            case 11: metricsFlow(t); break;
            case 12: undoFlow(t, s); break;
            default: break;
        }
    }
    return 0;
}

}  // namespace fittrack
