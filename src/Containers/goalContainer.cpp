#include "goalContainer.hpp"
#include "dateUtils.hpp"
#include "timeUtils.hpp"
#include <algorithm>

std::string GoalContainer::name() const
{
    return "Goals";
}

std::string GoalContainer::entryNoun() const
{
    return "goal";
}

std::string GoalContainer::subtitle() const
{
    //The count is one of the tiles below, so repeating it here would be the
    //same number twice on one screen.
    return "";
}

void GoalContainer::drawEditor()
{
    //Hints inside the fields rather than labels beside them: the field says
    //what it is, so nothing has to be explained twice.
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##name", "Goal", nameBuffer, IM_ARRAYSIZE(nameBuffer));

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextMultiline("##content", contentBuffer, IM_ARRAYSIZE(contentBuffer),
                              ImVec2(0, 90));
    if (contentBuffer[0] == '\0')
    {
        theme::subtleText("Optional detail");
    }
}

GoalEntry GoalContainer::buildEntry() const
{
    //id 0 means "not saved yet" -- saveEntry() fills in the real one.
    return GoalEntry(0, contentBuffer, currentTimeString(), nameBuffer);
}

void GoalContainer::clearEditor()
{
    contentBuffer[0] = '\0';
    nameBuffer[0] = '\0';
}

void GoalContainer::drawSummary()
{
    const std::vector<GoalEntry>& goals = getEntryCon();
    if (goals.empty())
    {
        return;
    }

    const std::string today = todayDate();

    int thisWeek = 0;
    int detailed = 0;
    std::string newest;

    for (const GoalEntry& goal : goals)
    {
        const std::string date = dateFromStamp(goal.time);
        if (!date.empty())
        {
            //daysBetween returns 0 for an unreadable date, which would count an
            //old row as today, so the empty check above has to come first.
            const int age = daysBetween(date, today);
            if (age >= 0 && age < 7)
            {
                ++thisWeek;
            }
            if (date > newest)
            {
                newest = date;
            }
        }

        if (!goal.content.empty())
        {
            ++detailed;
        }
    }

    const int total = static_cast<int>(goals.size());
    const float width = std::min(240.0f, ImGui::GetContentRegionAvail().x / 3.0f);

    char buffer[32];

    std::snprintf(buffer, sizeof(buffer), "%d", total);
    theme::statTile(buffer, total == 1 ? "goal" : "goals", theme::textPrimary, width, fontHeader);

    std::snprintf(buffer, sizeof(buffer), "%d", thisWeek);
    theme::statTile(buffer, "added this week", thisWeek > 0 ? theme::accent : theme::textMuted,
                    width, fontHeader);

    std::snprintf(buffer, sizeof(buffer), "%d/%d", detailed, total);
    theme::statTile(buffer, "with detail", theme::textPrimary, width, fontHeader);

    //Closes the row of tiles, which each left the cursor mid-line.
    ImGui::NewLine();

    if (!newest.empty())
    {
        theme::subtleText("Last added %s", prettyDate(newest).c_str());
    }

    theme::sectionBreak();
}

void GoalContainer::drawEntry(const GoalEntry& entry)
{
    //Rows written before goals had a name field have only their content, so it
    //becomes the heading rather than leaving the card with a muted line and no
    //title above it.
    const bool named = !entry.goalName.empty();

    if (named)
    {
        ImGui::TextUnformatted(entry.goalName.c_str());
    }

    if (!entry.content.empty())
    {
        if (named)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, theme::textMuted);
        }
        ImGui::TextWrapped("%s", entry.content.c_str());
        if (named)
        {
            ImGui::PopStyleColor();
        }
    }

    //"3 days ago" places a goal faster than a full timestamp does.
    theme::subtleText("%s", relativeDay(entry.time).c_str());
}
