#include "goalContainer.hpp"
#include "timeUtils.hpp"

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
    const int count = getEntryConSize();
    return (count == 1) ? "1 goal" : std::to_string(count) + " goals";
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

void GoalContainer::drawEntry(const GoalEntry& entry)
{
    if (!entry.goalName.empty())
    {
        ImGui::TextUnformatted(entry.goalName.c_str());
    }

    if (!entry.content.empty())
    {
        theme::mutedText("%s", entry.content.c_str());
    }

    theme::subtleText("%s", entry.time.c_str());
}
