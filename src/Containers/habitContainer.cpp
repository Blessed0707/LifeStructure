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
// Summary band
// ---------------------------------------------------------------------------

void HabitContainer::drawSummary()
{
    const std::vector<HabitEntry>& habits = getEntryCon();
    if (habits.empty())
    {
        return;
    }

    const std::string today = todayDate();

    int doneToday = 0;
    int bestStreak = 0;
    int earned = 0;

    for (const HabitEntry& habit : habits)
    {
        const HabitStats stats = computeStats(datesFor(habit.id), today);

        if (isDoneOn(habit.id, today))
        {
            ++doneToday;
        }
        if (stats.longestStreak > bestStreak)
        {
            bestStreak = stats.longestStreak;
        }
        if (stats.currentStreak >= habit.targetStreak)
        {
            ++earned;
        }
    }

    const int total = static_cast<int>(habits.size());

    //Four tiles sharing the width, but capped: stretched to a quarter of a wide
    //window each one is mostly empty box around a single digit.
    const float width = std::min(240.0f, ImGui::GetContentRegionAvail().x / 4.0f);

    char buffer[32];

    std::snprintf(buffer, sizeof(buffer), "%d/%d", doneToday, total);
    const bool allDone = (doneToday == total);
    theme::statTile(buffer, "done today", allDone ? theme::success : theme::textPrimary, width,
                    fontHeader);

    std::snprintf(buffer, sizeof(buffer), "%d", total);
    theme::statTile(buffer, total == 1 ? "habit" : "habits", theme::textPrimary, width, fontHeader);

    std::snprintf(buffer, sizeof(buffer), "%d", bestStreak);
    theme::statTile(buffer, "best streak", theme::accent, width, fontHeader);

    std::snprintf(buffer, sizeof(buffer), "%d", earned);
    theme::statTile(buffer, earned == 1 ? "reward earned" : "rewards earned",
                    earned > 0 ? theme::success : theme::textMuted, width, fontHeader);

    //Closes the row of tiles, which each left the cursor mid-line.
    ImGui::NewLine();

    theme::sectionBreak();
}

// ---------------------------------------------------------------------------
// One habit in the checklist
// ---------------------------------------------------------------------------

namespace
{

//Geometry of one cell in the history grid.
constexpr float kCell = 14.0f;
constexpr float kCellGap = 4.0f;
constexpr float kLabelColumn = 22.0f;

} // namespace

float HabitContainer::historyGridWidth()
{
    return kLabelColumn + static_cast<float>(kHistoryWeeks) * (kCell + kCellGap);
}

void HabitContainer::drawHistoryGrid(int habitId, const std::string& today) const
{
    const int todayWeekday = weekdayIndex(today);
    if (todayWeekday < 0)
    {
        return;
    }

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetCursorScreenPos();

    //Room above the grid for the month labels.
    const float headerHeight = ImGui::GetTextLineHeight() + 4.0f;
    const float gridTop = origin.y + headerHeight;

    //Rows are weekdays, Sunday at the top; columns are weeks, oldest on the
    //left. The newest column is the week in progress, so the days below
    //today's row in it have not happened yet and are left blank.
    const char* const rowLabels[7] = {"", "M", "", "W", "", "F", ""};

    for (int row = 0; row < 7; ++row)
    {
        if (rowLabels[row][0] == '\0')
        {
            continue;
        }
        const ImVec2 at(origin.x, gridTop + static_cast<float>(row) * (kCell + kCellGap));
        draw->AddText(at, ImGui::GetColorU32(theme::textSubtle), rowLabels[row]);
    }

    std::string hoveredDay;
    bool hoveredDone = false;
    std::string lastMonth;

    for (int column = 0; column < kHistoryWeeks; ++column)
    {
        const float x = origin.x + kLabelColumn + static_cast<float>(column) * (kCell + kCellGap);

        for (int row = 0; row < 7; ++row)
        {
            //Days back from today: whole weeks for the column, then the
            //weekday offset within the week.
            const int offset = (kHistoryWeeks - 1 - column) * 7 + (todayWeekday - row);
            if (offset < 0)
            {
                continue; //later this week; not here yet
            }

            const std::string day = addDays(today, -offset);
            if (day.empty())
            {
                continue;
            }

            const bool done = isDoneOn(habitId, day);
            const float y = gridTop + static_cast<float>(row) * (kCell + kCellGap);
            const ImVec2 min(x, y);
            const ImVec2 max(x + kCell, y + kCell);

            draw->AddRectFilled(min, max,
                                ImGui::GetColorU32(done ? theme::success : theme::bgInput), 3.0f);

            //Today gets a ring rather than a different fill, so "done" stays
            //the only thing colour means.
            if (offset == 0)
            {
                draw->AddRect(min, max, ImGui::GetColorU32(theme::accent), 3.0f, 0, 2.0f);
            }

            if (ImGui::IsMouseHoveringRect(min, max))
            {
                hoveredDay = day;
                hoveredDone = done;
            }

            //A month label above the column it starts in, so the axis is
            //readable without crowding every week with a date.
            if (row == 0)
            {
                const std::string month = monthAbbrev(day);
                if (month != lastMonth)
                {
                    draw->AddText(ImVec2(x, origin.y), ImGui::GetColorU32(theme::textSubtle),
                                  month.c_str());
                    lastMonth = month;
                }
            }
        }
    }

    const float height = headerHeight + 7.0f * (kCell + kCellGap) - kCellGap;
    ImGui::Dummy(ImVec2(historyGridWidth(), height));

    if (!hoveredDay.empty())
    {
        ImGui::SetTooltip("%s  %s", prettyDate(hoveredDay).c_str(),
                          hoveredDone ? "done" : "missed");
    }
}

void HabitContainer::drawHabitFigures(int habitId, const HabitStats& stats,
                                      const std::string& today) const
{
    const std::vector<std::string> dates = datesFor(habitId);

    const int window = 30;
    const int recent = completionsInWindow(dates, today, window);
    const int rate = (recent * 100) / window;

    //Compact enough to sit on one line, so the card gains detail without
    //gaining height.
    theme::subtleText("best %d", stats.longestStreak);
    ImGui::SameLine();
    theme::subtleText("  ·  %d total", stats.totalCompletions);
    ImGui::SameLine();
    theme::subtleText("  ·  %d%% over %d days", rate, window);
}

void HabitContainer::drawProgress(const HabitEntry& entry, const HabitStats& stats) const
{
    //targetStreak is clamped to at least 1 when a habit is created, so this
    //cannot divide by zero. Older rows are guarded anyway.
    const int target = std::max(1, entry.targetStreak);
    const float fraction =
        std::min(1.0f, static_cast<float>(stats.currentStreak) / static_cast<float>(target));

    char label[48];
    std::snprintf(label, sizeof(label), "%d / %d days", stats.currentStreak, target);

    //Capped rather than stretched: a bar the width of the card reads as an
    //empty trough, and the fraction is no easier to judge for being longer.
    const float labelWidth = ImGui::CalcTextSize(label).x + ImGui::GetStyle().ItemSpacing.x;
    const float room = ImGui::GetContentRegionAvail().x - labelWidth;
    const float barWidth = std::max(120.0f, std::min(320.0f, room));

    theme::progress(fraction, label, barWidth);
}

void HabitContainer::drawEntry(const HabitEntry& entry)
{
    const std::string today = todayDate();
    const HabitStats stats = computeStats(datesFor(entry.id), today);
    const bool earned = stats.currentStreak >= entry.targetStreak;

    //Two columns when the card is wide enough for both, stacked when it is not,
    //so narrowing the window degrades instead of clipping.
    const float gridWidth = historyGridWidth();
    const float gap = 28.0f;
    const float available = ImGui::GetContentRegionAvail().x;
    const bool sideBySide = available > gridWidth + gap + 320.0f;
    const float leftWidth = sideBySide ? available - gridWidth - gap : available;

    ImGui::BeginChild("##left", ImVec2(leftWidth, 0), ImGuiChildFlags_AutoResizeY);

    //Long descriptions wrap inside the column rather than running under the
    //grid beside it.
    ImGui::PushTextWrapPos(0.0f);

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

    if (!entry.content.empty())
    {
        theme::mutedText("%s", entry.content.c_str());
    }

    //ItemSpacing already puts 12px between rows, so extra Dummy spacers here
    //were adding a third gap on top of two.
    drawProgress(entry, stats);
    drawHabitFigures(entry.id, stats, today);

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

    ImGui::PopTextWrapPos();
    ImGui::EndChild();

    //The grid sits to the right of everything above, filling the width a card
    //on a wide window otherwise wastes.
    if (sideBySide)
    {
        ImGui::SameLine(0.0f, gap);
    }
    else
    {
        theme::verticalSpace(8.0f);
    }

    drawHistoryGrid(entry.id, today);
}
