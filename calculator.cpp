#include "fittrack/calculator.hpp"

#include <algorithm>

namespace fittrack::calc {

double bmi(double kg, double cm) {
    const double m = cm / 100.0;
    return m > 0 ? kg / (m * m) : 0;
}

std::string bmiCategory(double v) {
    if (v < 18.5) return "Zayıf";
    if (v < 25.0) return "Normal";
    if (v < 30.0) return "Fazla kilolu";
    return "Obez";
}

double bmr(const Profile& p) {
    const double base = 10.0 * p.weightKg + 6.25 * p.heightCm - 5.0 * p.age;
    return base + (p.sex == Sex::Male ? 5.0 : -161.0);
}

double activityFactor(ActivityLevel a) {
    switch (a) {
        case ActivityLevel::Sedentary: return 1.2;
        case ActivityLevel::Light: return 1.375;
        case ActivityLevel::Moderate: return 1.55;
        case ActivityLevel::Active: return 1.725;
        case ActivityLevel::VeryActive: return 1.9;
    }
    return 1.2;
}

double tdee(const Profile& p) { return bmr(p) * activityFactor(p.activity); }

double dailyCalorieTarget(const Profile& p) {
    const double maintenance = tdee(p);
    const double floorKcal = p.sex == Sex::Male ? 1500.0 : 1200.0;
    switch (p.goal) {
        case Goal::Lose: return std::max(maintenance - 500.0, floorKcal);
        case Goal::Gain: return maintenance + 300.0;
        case Goal::Maintain: break;
    }
    return maintenance;
}

Macros macroTargets(const Profile& p, double kcal) {
    double perKg = 1.6;
    if (p.goal == Goal::Lose) perKg = 2.0;
    else if (p.goal == Goal::Gain) perKg = 1.8;
    const double protein = perKg * p.weightKg;
    const double fat = 0.25 * kcal / 9.0;
    const double carb = std::max(0.0, (kcal - protein * 4.0 - fat * 9.0) / 4.0);
    return {protein, carb, fat};
}

double caloriesBurned(double met, double kg, int minutes) {
    return met * kg * (minutes / 60.0);
}

double oneRepMax(double weightKg, int reps) {
    if (reps <= 1) return weightKg;
    return weightKg * (1.0 + reps / 30.0);
}

double idealWaterMl(double kg) { return kg * 35.0; }

}  // namespace fittrack::calc
