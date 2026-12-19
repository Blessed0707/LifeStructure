#include "habitEntry.hpp"
#include <iostream>
#include <utility>

HabitEntry::HabitEntry(int id,
                       std::string content,
                       std::string time,
                       std::string habitName,
                       int targetStreak,
                       std::string reward):
    Entry(id, std::move(content), std::move(time)),
    habitName(std::move(habitName)),
    targetStreak(targetStreak),
    reward(std::move(reward))
{}

void HabitEntry::display() const
{
    //id is the real SQLite rowid, so it is printed as-is.
    std::cout << "-----Habit #" << id << "-----" << std::endl;
    if (!habitName.empty())
    {
        std::cout << "Name: [ " << habitName << " ]" << std::endl;
    }
    std::cout << "Target: [ " << targetStreak << " days in a row ]" << std::endl;
    if (!reward.empty())
    {
        std::cout << "Reward: [ " << reward << " ]" << std::endl;
    }
    std::cout << "Started: [ " << time << " ]" << std::endl;
    std::cout << "About:\n" << content << std::endl;
    std::cout << "-----Habit End-----" << std::endl;
}
