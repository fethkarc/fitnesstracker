#pragma once
// İş mantığı: kayıtlar, özetler, raporlar, rekorlar.
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "fittrack/models.hpp"

namespace fittrack {

struct DailySummary {
    std::string date;
    double kcalIn = 0, protein = 0, carb = 0, fat = 0;
    double kcalOut = 0;
    int waterMl = 0;
    int workoutCount = 0;
};

struct WeeklyReport {
    std::vector<DailySummary> days;  // eskiden yeniye 7 gün
    double avgKcalIn = 0;            // yalnızca öğün girilen günlerin ortalaması
    double totalKcalOut = 0;
    int activeDays = 0;
    int totalWorkouts = 0;
    std::map<std::string, int> setsByMuscle;
};

struct PersonalRecord {
    std::string exercise;
    double weightKg = 0;
    int reps = 0;
    double oneRm = 0;
    std::string date;
};

class Tracker {
public:
    explicit Tracker(Data data = {});

    const Data& data() const { return data_; }
    const Profile* profile() const;
    void setProfile(const Profile& p);

    WorkoutEntry logStrength(const std::string& date, const Exercise& ex, int sets, int reps, double kg);
    WorkoutEntry logCardio(const std::string& date, const Exercise& ex, int minutes);
    MealEntry logMeal(const std::string& date, const std::string& meal, const Food& food, double grams);
    void logWeight(const std::string& date, double kg);
    void addWater(const std::string& date, int ml);

    bool removeLastWorkout();
    bool removeLastMeal();

    DailySummary summary(const std::string& date) const;
    WeeklyReport weeklyReport(const std::string& endDate) const;
    int currentStreak(const std::string& today) const;
    std::vector<PersonalRecord> personalRecords() const;
    double bestOneRm(const std::string& exercise) const;
    std::optional<double> weightChange(const std::string& endDate, int days) const;
    std::optional<double> goalProgress() const;  // % (0-100)

private:
    double bodyWeight() const;
    Data data_;
};

}  // namespace fittrack
