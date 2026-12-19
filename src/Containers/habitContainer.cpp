#include "habitContainer.hpp"
#include "dateUtils.hpp"
#include "timeUtils.hpp"
#include <algorithm>
#include <cstdio>

std::string HabitContainer::name() const
{
    return "Habits";
}

std::string HabitContainer::entryNoun() const
{
    return "habit";
}

std::string HabitContainer::subtitle() const
{
    //A daily checklist should say which day it is checking off.
    return prettyDate(todayDate());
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
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##name", "Habit", nameBuffer, IM_ARRAYSIZE(nameBuffer));

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##reward", "Reward", rewardBuffer, IM_ARRAYSIZE(rewardBuffer));

    ImGui::SetNextItemWidth(120.0f);
    ImGui::InputInt("days to earn it", &targetInput);
    //A target below one can never be met and would divide by zero below.
    targetInput = std::max(1, targetInput);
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
    //Seven small squares, oldest on the left, drawn rather than written: a
    //glanceable week beats a sentence describing one.
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const float box = 13.0f;
    const float gap = 5.0f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    for (int offset = 6; offset >= 0; --offset)
    {
        const std::string day = addDays(today, -offset);
        const bool done = isDoneOn(habitId, day);

        const float x = origin.x + static_cast<float>(6 - offset) * (box + gap);
        const ImVec2 min(x, origin.y);
        const ImVec2 max(x + box, origin.y + box);

        ImVec4 fill = done ? theme::success : theme::bgInput;
        if (!done)
        {
            fill.w = 1.0f;
        }
        draw->AddRectFilled(min, max, ImGui::GetColorU32(fill), 3.0f);
    }

    ImGui::Dummy(ImVec2(7.0f * (box + gap), box));
    if (ImGui::IsItemHovered())
    {
        ImGui::SetTooltip("The last 7 days");
    }
}

void HabitContainer::drawProgress(const HabitEntry& entry, const HabitStats& stats) const
{
    //targetStreak is clamped to at least 1 when a habit is created, so this
    //cannot divide by zero. Older rows are guarded anyway.
    const int target = std::max(1, entry.targetStreak);
    const float fraction =
        std::min(1.0f, static_cast<float>(stats.currentStreak) / static_cast<float>(target));

    char label[48];
    std::snprintf(label, sizeof(label), "%d / %d", stats.currentStreak, target);
    theme::progress(fraction, label, 180.0f);

    if (stats.longestStreak > stats.currentStreak)
    {
        ImGui::SameLine();
        theme::subtleText("best %d", stats.longestStreak);
    }
}

void HabitContainer::drawEntry(const HabitEntry& entry)
{
    const std::string today = todayDate();
    const HabitStats stats = computeStats(datesFor(entry.id), today);
    const bool earned = stats.currentStreak >= entry.targetStreak;

    //In an immediate-mode GUI the checkbox reports the click in the same call
    //that draws it, which is why drawEntry cannot be const.
    bool doneToday = isDoneOn(entry.id, today);
    if (ImGui::Checkbox("##done", &doneToday))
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

    ImGui::SameLine();
    if (!entry.habitName.empty())
    {
        ImGui::TextUnformatted(entry.habitName.c_str());
    }

    //A streak worth noticing gets a pill; a cold one stays quiet.
    if (stats.currentStreak > 0)
    {
        char streak[32];
        std::snprintf(streak, sizeof(streak), "%d day%s", stats.currentStreak,
                      stats.currentStreak == 1 ? "" : "s");
        ImGui::SameLine();
        theme::badge(streak, earned ? theme::success : theme::accent);
    }

    theme::verticalSpace(2.0f);
    drawProgress(entry, stats);
    theme::verticalSpace(2.0f);
    drawRecentDays(entry.id, today);

    if (!entry.reward.empty())
    {
        if (earned)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, theme::success);
            ImGui::Text("Earned: %s", entry.reward.c_str());
            ImGui::PopStyleColor();
        }
        else
        {
            theme::subtleText("%d more for %s", entry.targetStreak - stats.currentStreak,
                              entry.reward.c_str());
        }
    }
}
