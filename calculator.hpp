#pragma once
// Vücut ölçüleri, kalori ve makro hesaplamaları.
#include <string>

#include "fittrack/models.hpp"

namespace fittrack::calc {

struct Macros {
    double protein;  // gram
    double carb;     // gram
    double fat;      // gram
};

double bmi(double kg, double cm);
std::string bmiCategory(double bmi);

// Mifflin-St Jeor denklemi (kcal/gün)
double bmr(const Profile& p);
double activityFactor(ActivityLevel a);
double tdee(const Profile& p);
// Hedefe göre günlük kalori: kilo ver -500, kilo al +300 (alt sınır korumalı)
double dailyCalorieTarget(const Profile& p);
Macros macroTargets(const Profile& p, double kcal);

// kcal = MET * kg * saat
double caloriesBurned(double met, double kg, int minutes);
// Epley formülü
double oneRepMax(double weightKg, int reps);
// Günlük su hedefi (ml), ~35 ml/kg
double idealWaterMl(double kg);

}  // namespace fittrack::calc
