#include "fittrack/storage.hpp"

#include <fstream>

#include "fittrack/util.hpp"

namespace fittrack {
namespace fs = std::filesystem;
using util::fmt;

namespace {

template <class E>
E enumFrom(int v, int maxV, E fallback) {
    return (v >= 0 && v <= maxV) ? static_cast<E>(v) : fallback;
}

// Her satırı ayrıştırıp fn'e (alanlar) olarak verir; bozuk satırlar atlanır.
template <class Fn>
void readRows(const fs::path& file, size_t fields, Fn fn) {
    std::ifstream in(file);
    std::string line;
    while (std::getline(in, line)) {
        if (util::trim(line).empty() || line[0] == '#') continue;
        auto cols = util::split(line, '\t');
        if (cols.size() >= fields) fn(cols);
    }
}

}  // namespace

Data Storage::load() const {
    Data d;

    // Profil: anahtar=değer
    {
        std::ifstream in(dir_ / "profile.txt");
        std::string line;
        Profile p;
        bool any = false;
        while (std::getline(in, line)) {
            const auto eq = line.find('=');
            if (eq == std::string::npos) continue;
            const std::string k = line.substr(0, eq), v = line.substr(eq + 1);
            double x = 0;
            any = true;
            if (k == "name") p.name = v;
            else if (k == "age" && util::toDouble(v, x)) p.age = static_cast<int>(x);
            else if (k == "sex" && util::toDouble(v, x)) p.sex = enumFrom(static_cast<int>(x), 1, Sex::Male);
            else if (k == "height" && util::toDouble(v, x)) p.heightCm = x;
            else if (k == "weight" && util::toDouble(v, x)) p.weightKg = x;
            else if (k == "activity" && util::toDouble(v, x)) p.activity = enumFrom(static_cast<int>(x), 4, ActivityLevel::Moderate);
            else if (k == "goal" && util::toDouble(v, x)) p.goal = enumFrom(static_cast<int>(x), 2, Goal::Maintain);
            else if (k == "target" && util::toDouble(v, x)) p.targetWeightKg = x;
        }
        if (any) d.profile = p;
    }

    readRows(dir_ / "workouts.tsv", 7, [&](const std::vector<std::string>& c) {
        WorkoutEntry e;
        e.date = c[0]; e.exercise = c[1];
        util::toInt(c[2], e.sets); util::toInt(c[3], e.reps);
        util::toDouble(c[4], e.weightKg); util::toInt(c[5], e.minutes);
        util::toDouble(c[6], e.calories);
        d.workouts.push_back(e);
    });

    readRows(dir_ / "meals.tsv", 8, [&](const std::vector<std::string>& c) {
        MealEntry e;
        e.date = c[0]; e.meal = c[1]; e.food = c[2];
        util::toDouble(c[3], e.grams); util::toDouble(c[4], e.kcal);
        util::toDouble(c[5], e.protein); util::toDouble(c[6], e.carb);
        util::toDouble(c[7], e.fat);
        d.meals.push_back(e);
    });

    readRows(dir_ / "weights.tsv", 2, [&](const std::vector<std::string>& c) {
        WeightEntry e;
        e.date = c[0];
        if (util::toDouble(c[1], e.kg)) d.weights.push_back(e);
    });

    readRows(dir_ / "water.tsv", 2, [&](const std::vector<std::string>& c) {
        WaterEntry e;
        e.date = c[0];
        if (util::toInt(c[1], e.ml)) d.water.push_back(e);
    });

    return d;
}

bool Storage::save(const Data& d) const {
    std::error_code ec;
    fs::create_directories(dir_, ec);
    if (ec) return false;

    auto open = [&](const char* name) { return std::ofstream(dir_ / name, std::ios::trunc); };

    {
        auto out = open("profile.txt");
        if (!out) return false;
        if (d.profile) {
            const Profile& p = *d.profile;
            out << "name=" << util::sanitize(p.name) << '\n'
                << "age=" << p.age << '\n'
                << "sex=" << static_cast<int>(p.sex) << '\n'
                << "height=" << fmt(p.heightCm, 1) << '\n'
                << "weight=" << fmt(p.weightKg, 2) << '\n'
                << "activity=" << static_cast<int>(p.activity) << '\n'
                << "goal=" << static_cast<int>(p.goal) << '\n'
                << "target=" << fmt(p.targetWeightKg, 2) << '\n';
        }
    }
    {
        auto out = open("workouts.tsv");
        if (!out) return false;
        out << "# date\texercise\tsets\treps\tweight_kg\tminutes\tcalories\n";
        for (const auto& e : d.workouts)
            out << e.date << '\t' << util::sanitize(e.exercise) << '\t' << e.sets << '\t' << e.reps << '\t'
                << fmt(e.weightKg, 2) << '\t' << e.minutes << '\t' << fmt(e.calories, 1) << '\n';
    }
    {
        auto out = open("meals.tsv");
        if (!out) return false;
        out << "# date\tmeal\tfood\tgrams\tkcal\tprotein\tcarb\tfat\n";
        for (const auto& e : d.meals)
            out << e.date << '\t' << util::sanitize(e.meal) << '\t' << util::sanitize(e.food) << '\t'
                << fmt(e.grams, 1) << '\t' << fmt(e.kcal, 1) << '\t' << fmt(e.protein, 1) << '\t'
                << fmt(e.carb, 1) << '\t' << fmt(e.fat, 1) << '\n';
    }
    {
        auto out = open("weights.tsv");
        if (!out) return false;
        out << "# date\tkg\n";
        for (const auto& e : d.weights) out << e.date << '\t' << fmt(e.kg, 2) << '\n';
    }
    {
        auto out = open("water.tsv");
        if (!out) return false;
        out << "# date\tml\n";
        for (const auto& e : d.water) out << e.date << '\t' << e.ml << '\n';
    }
    return true;
}

}  // namespace fittrack
