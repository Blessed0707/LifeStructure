#pragma once
#include "entry.hpp"
#include <string>

/*
    HabitEntry
    The definition of a habit: what it is, how long a run earns the reward, and
    what the reward is. It does NOT hold the days it was completed -- those are
    HabitCompletion rows, because a habit has many of them.

    Plain data, like the other entry types: no SQLite (see
    storage/entryMapping.hpp) and no ImGui (see Containers/habitContainer.hpp).
    'content' from Entry is the description; 'time' is when it was created.
*/
struct HabitEntry : Entry
{
    std::string habitName;

    //Days in a row needed to earn the reward.
    int targetStreak = 5;

    //What the user promised themselves for reaching targetStreak.
    std::string reward;

    HabitEntry() = default;
    HabitEntry(int id,
               std::string content,
               std::string time,
               std::string habitName = "",
               int targetStreak = 5,
               std::string reward = "");

    //Terminal UI display
    void display() const;
};
