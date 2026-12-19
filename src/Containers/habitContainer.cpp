#include "habitContainer.hpp"
#include "dateUtils.hpp"
#include "timeUtils.hpp"
#include <algorithm>
#include <cstdio>

std::string HabitContainer::name() const
{
    return "Habits";
}

std::string HabitContainer::title() const
{
    return "Welcome To Habits";
}

std::string HabitContainer::subtitle() const
{
    //A daily checklist should say which day it is checking off.
    return "Today is " + prettyDate(todayDate());
}

std::string HabitContainer::entryNoun() const
{
    return "Habit";
}

// ---------------------------------------------------------------------------
// Loading
// ---------------------------------------------------------------------------

bool HabitContainer::loadStorage()
{
    //Both halves have to come back together: the habits, and the days they
    //were completed. Table::load() clears its vector first, so re-entering the
    //screen refreshes rather than duplicating.
    const bool habitsLoaded = EntryFeature<HabitEntry>::loadStorage();
    const bool logLoaded = completionStore.load(completionLog);
    return habitsLoaded && logLoaded;
}

// ---------------------------------------------------------------------------
// Completion log
// ---------------------------------------------------------------------------

const HabitCompletion* HabitContainer::findCompletion(int habitId, const std::string& day) const
{
    for (const HabitCompletion& done : completionLog)
    {
        if (done.habitId == habitId && done.doneOn == day)
        {
            return &done;
        }
    }
    return nullptr;
}

bool HabitContainer::isDoneOn(int habitId, const std::string& day) const
{
    return findCompletion(habitId, day) != nullptr;
}

void HabitContainer::markDone(int habitId, const std::string& day)
{
    //Ticking the same day twice would double-count it, so stop early.
    if (isDoneOn(habitId, day))
    {
        return;
    }

    HabitCompletion done(0, habitId, day);
    if (completionStore.insert(done))
    {
        //insert() filled in done.id, so the in-memory copy can be deleted later.
        completionLog.push_back(done);
    }
}

void HabitContainer::unmarkDone(int habitId, const std::string& day)
{
    const HabitCompletion* existing = findCompletion(habitId, day);
    if (existing == nullptr)
    {
        return;
    }

    //Read the id out before the row is erased, since 'existing' points into
    //the vector that is about to change.
    const int rowId = existing->id;

    if (!completionStore.deleteById(rowId))
    {
        return;
    }

    completionLog.erase(std::remove_if(completionLog.begin(), completionLog.end(),
                                       [rowId](const HabitCompletion& done)
                                       { return done.id == rowId; }),
                        completionLog.end());
}

std::vector<std::string> HabitContainer::datesFor(int habitId) const
{
    std::vector<std::string> dates;
    for (const HabitCompletion& done : completionLog)
    {
        if (done.habitId == habitId)
        {
            dates.push_back(done.doneOn);
        }
    }
    return dates;
}

bool HabitContainer::deleteEntry(int id)
{
    //Clear the child rows first. SQLite is not enforcing a foreign key here, so
    //skipping this would leave completions pointing at a habit that is gone --
    //and a future habit could reuse the id and inherit them.
    for (const HabitCompletion& done : completionLog)
    {
        if (done.habitId == id)
        {
            completionStore.deleteById(done.id);
        }
    }

    completionLog.erase(std::remove_if(completionLog.begin(), completionLog.end(),
                                       [id](const HabitCompletion& done)
                                       { return done.habitId == id; }),
                        completionLog.end());

    return EntryFeature<HabitEntry>::deleteEntry(id);
}

// ---------------------------------------------------------------------------
// Editor
// ---------------------------------------------------------------------------

void HabitContainer::drawEditor()
{
    ImGui::Text("Build a Habit");

    ImGui::InputText("Habit Name", nameBuffer, IM_ARRAYSIZE(nameBuffer));

    std::string description = "What are you building?\n\n";
    description += "Small, Daily, Repeatable";
    ImGui::InputTextMultiline(description.c_str(), contentBuffer, IM_ARRAYSIZE(contentBuffer),
                              ImVec2(400, 80));

    ImGui::InputInt("Days in a Row for the Reward", &targetInput);
    //A target below one can never be met and would divide by zero in the
    //progress bar.
    targetInput = std::max(1, targetInput);

    ImGui::InputText("Reward", rewardBuffer, IM_ARRAYSIZE(rewardBuffer));
}

HabitEntry HabitContainer::buildEntry() const
{
    //id 0 means "not saved yet" -- saveEntry() fills in the real one.
    return HabitEntry(0, contentBuffer, currentTimeString(), nameBuffer, targetInput, rewardBuffer);
}

void HabitContainer::clearEditor()
{
    contentBuffer[0] = '\0';
    nameBuffer[0] = '\0';
    rewardBuffer[0] = '\0';
    targetInput = 5;
}

// ---------------------------------------------------------------------------
// One habit in the checklist
// ---------------------------------------------------------------------------

void HabitContainer::drawRecentDays(int habitId, const std::string& today) const
{
    ImGui::Text("Last 7 days:");
    ImGui::SameLine();

    //Oldest first, so the row reads left to right like a calendar.
    for (int offset = 6; offset >= 0; --offset)
    {
        const std::string day = addDays(today, -offset);
        ImGui::SameLine();
        ImGui::TextUnformatted(isDoneOn(habitId, day) ? "[x]" : "[ ]");

        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("%s", prettyDate(day).c_str());
        }
    }
}

void HabitContainer::drawProgress(const HabitEntry& entry, const HabitStats& stats) const
{
    ImGui::Text("Current streak: %d  |  Best: %d  |  Total days: %d", stats.currentStreak,
                stats.longestStreak, stats.totalCompletions);

    const bool earned = stats.currentStreak >= entry.targetStreak;

    //targetStreak is clamped to at least 1 when a habit is created, so this
    //cannot divide by zero. Older rows are guarded anyway.
    const int target = std::max(1, entry.targetStreak);
    const float progress =
        std::min(1.0f, static_cast<float>(stats.currentStreak) / static_cast<float>(target));

    char overlay[64];
    std::snprintf(overlay, sizeof(overlay), "%d / %d days", stats.currentStreak, target);
    ImGui::ProgressBar(progress, ImVec2(260, 0), overlay);

    if (entry.reward.empty())
    {
        return;
    }

    if (earned)
    {
        ImGui::TextColored(ImVec4(0.45f, 0.85f, 0.45f, 1.0f), "Reward earned: %s",
                           entry.reward.c_str());
    }
    else
    {
        ImGui::Text("%d more to earn: %s", entry.targetStreak - stats.currentStreak,
                    entry.reward.c_str());
    }
}

void HabitContainer::drawEntry(const HabitEntry& entry)
{
    //Every habit draws the same widget labels, so without a unique scope ImGui
    //would treat every checkbox as the same widget and they would all toggle
    //together. The database id is unique per habit, so it makes the scope.
    ImGui::PushID(entry.id);

    const std::string today = todayDate();
    const HabitStats stats = computeStats(datesFor(entry.id), today);

    if (!entry.habitName.empty())
    {
        ImGui::Text("%s", entry.habitName.c_str());
    }

    //In an immediate-mode GUI the checkbox reports the click in the same call
    //that draws it, which is why drawEntry cannot be const.
    bool doneToday = isDoneOn(entry.id, today);
    if (ImGui::Checkbox("Done today", &doneToday))
    {
        if (doneToday)
        {
            markDone(entry.id, today);
        }
        else
        {
            unmarkDone(entry.id, today);
        }
    }

    drawProgress(entry, stats);
    drawRecentDays(entry.id, today);

    if (!entry.content.empty())
    {
        ImGui::TextWrapped("%s", entry.content.c_str());
    }

    ImGui::PopID();
}
