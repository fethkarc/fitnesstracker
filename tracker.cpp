#include "fittrack/tracker.hpp"

#include <algorithm>
#include <cmath>
#include <set>

#include "fittrack/calculator.hpp"
#include "fittrack/database.hpp"
#include "fittrack/date_utils.hpp"

namespace fittrack {

Tracker::Tracker(Data data) : data_(std::move(data)) {}

const Profile* Tracker::profile() const { return data_.profile ? &*data_.profile : nullptr; }

double Tracker::bodyWeight() const { return data_.profile ? data_.profile->weightKg : 70.0; }

void Tracker::setProfile(const Profile& p) {
    data_.profile = p;
    logWeight(date::today(), p.weightKg);
}

void Tracker::logWeight(const std::string& d, double kg) {
    auto it = std::find_if(data_.weights.begin(), data_.weights.end(),
                           [&](const WeightEntry& e) { return e.date == d; });
    if (it != data_.weights.end()) it->kg = kg;
    else data_.weights.push_back({d, kg});
    std::stable_sort(data_.weights.begin(), data_.weights.end(),
                     [](const WeightEntry& a, const WeightEntry& b) { return a.date < b.date; });
    if (data_.profile) data_.profile->weightKg = data_.weights.back().kg;
}

WorkoutEntry Tracker::logStrength(const std::string& d, const Exercise& ex, int sets, int reps, double kg) {
    // Süre tahmini: set başına ~2,5 dk (çalışma + dinlenme)
    const int minutes = std::max(1, static_cast<int>(std::lround(sets * 2.5)));
    WorkoutEntry e;
    e.date = d; e.exercise = ex.name; e.sets = sets; e.reps = reps; e.weightKg = kg;
    e.minutes = minutes;
    e.calories = calc::caloriesBurned(ex.met, bodyWeight(), minutes);
    data_.workouts.push_back(e);
    return e;
}

WorkoutEntry Tracker::logCardio(const std::string& d, const Exercise& ex, int minutes) {
    WorkoutEntry e;
    e.date = d; e.exercise = ex.name; e.minutes = minutes;
    e.calories = calc::caloriesBurned(ex.met, bodyWeight(), minutes);
    data_.workouts.push_back(e);
    return e;
}

MealEntry Tracker::logMeal(const std::string& d, const std::string& meal, const Food& f, double grams) {
    const double k = grams / 100.0;
    MealEntry e;
    e.date = d; e.meal = meal; e.food = f.name; e.grams = grams;
    e.kcal = f.kcal * k; e.protein = f.protein * k; e.carb = f.carb * k; e.fat = f.fat * k;
    data_.meals.push_back(e);
    return e;
}

void Tracker::addWater(const std::string& d, int ml) { data_.water.push_back({d, ml}); }

bool Tracker::removeLastWorkout() {
    if (data_.workouts.empty()) return false;
    data_.workouts.pop_back();
    return true;
}

bool Tracker::removeLastMeal() {
    if (data_.meals.empty()) return false;
    data_.meals.pop_back();
    return true;
}

DailySummary Tracker::summary(const std::string& d) const {
    DailySummary s;
    s.date = d;
    for (const auto& m : data_.meals) {
        if (m.date != d) continue;
        s.kcalIn += m.kcal; s.protein += m.protein; s.carb += m.carb; s.fat += m.fat;
    }
    for (const auto& w : data_.workouts) {
        if (w.date != d) continue;
        s.kcalOut += w.calories;
        ++s.workoutCount;
    }
    for (const auto& w : data_.water) if (w.date == d) s.waterMl += w.ml;
    return s;
}

WeeklyReport Tracker::weeklyReport(const std::string& end) const {
    WeeklyReport r;
    double sumIn = 0;
    int loggedDays = 0;
    for (int i = 6; i >= 0; --i) {
        DailySummary s = summary(date::addDays(end, -i));
        r.totalKcalOut += s.kcalOut;
        r.totalWorkouts += s.workoutCount;
        if (s.workoutCount > 0) ++r.activeDays;
        if (s.kcalIn > 0) { sumIn += s.kcalIn; ++loggedDays; }
        r.days.push_back(std::move(s));
    }
    r.avgKcalIn = loggedDays ? sumIn / loggedDays : 0;

    const std::string start = date::addDays(end, -6);
    for (const auto& w : data_.workouts) {
        if (w.date < start || w.date > end || w.sets <= 0) continue;
        if (const Exercise* ex = db::findExercise(w.exercise)) r.setsByMuscle[ex->muscleGroup] += w.sets;
    }
    return r;
}

int Tracker::currentStreak(const std::string& today) const {
    std::set<std::string> days;
    for (const auto& w : data_.workouts) days.insert(w.date);
    std::string d = days.count(today) ? today : date::addDays(today, -1);
    int n = 0;
    while (days.count(d)) { ++n; d = date::addDays(d, -1); }
    return n;
}

std::vector<PersonalRecord> Tracker::personalRecords() const {
    std::map<std::string, PersonalRecord> best;
    for (const auto& w : data_.workouts) {
        if (w.sets <= 0 || w.weightKg <= 0) continue;
        const double rm = calc::oneRepMax(w.weightKg, w.reps);
        auto it = best.find(w.exercise);
        if (it == best.end() || rm > it->second.oneRm)
            best[w.exercise] = {w.exercise, w.weightKg, w.reps, rm, w.date};
    }
    std::vector<PersonalRecord> out;
    for (auto& kv : best) out.push_back(kv.second);
    std::sort(out.begin(), out.end(),
              [](const PersonalRecord& a, const PersonalRecord& b) { return a.oneRm > b.oneRm; });
    return out;
}

double Tracker::bestOneRm(const std::string& exercise) const {
    double best = 0;
    for (const auto& w : data_.workouts)
        if (w.exercise == exercise && w.sets > 0 && w.weightKg > 0)
            best = std::max(best, calc::oneRepMax(w.weightKg, w.reps));
    return best;
}

std::optional<double> Tracker::weightChange(const std::string& end, int days) const {
    const std::string start = date::addDays(end, -days);
    std::vector<const WeightEntry*> in;
    for (const auto& w : data_.weights) if (w.date >= start && w.date <= end) in.push_back(&w);
    if (in.size() < 2) return std::nullopt;
    return in.back()->kg - in.front()->kg;
}

std::optional<double> Tracker::goalProgress() const {
    if (!data_.profile || data_.weights.empty()) return std::nullopt;
    const double start = data_.weights.front().kg;
    const double current = data_.weights.back().kg;
    const double target = data_.profile->targetWeightKg;
    if (std::fabs(start - target) < 0.05) return 100.0;
    return std::clamp((start - current) / (start - target) * 100.0, 0.0, 100.0);
}

}  // namespace fittrack
