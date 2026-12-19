#include "journalContainer.hpp"
#include "dateUtils.hpp"
#include "timeUtils.hpp"
#include <algorithm>
#include <iostream>

std::string JournalContainer::name() const
{
    return "Journal";
}

std::string JournalContainer::entryNoun() const
{
    return "entry";
}

std::string JournalContainer::subtitle() const
{
    //The count is one of the tiles below, so repeating it here would be the
    //same number twice on one screen.
    return "";
}

// ---------------------------------------------------------------------------
// GUI hooks: the parts EntryFeature cannot know about
// ---------------------------------------------------------------------------

void JournalContainer::drawEditor()
{
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextMultiline("##content", contentBuffer, IM_ARRAYSIZE(contentBuffer),
                              ImVec2(0, 140));
    if (contentBuffer[0] == '\0')
    {
        theme::subtleText("What happened today?");
    }

    theme::verticalSpace(2.0f);

    //Radio buttons on one line read as a single choice, which is what it is.
    theme::mutedText("Mood");
    ImGui::SameLine();
    ImGui::RadioButton("Happy", &moodChoice, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Neutral", &moodChoice, 1);
    ImGui::SameLine();
    ImGui::RadioButton("Sad", &moodChoice, 2);
}

JournalEntry JournalContainer::buildEntry() const
{
    //id 0 means "not saved yet" -- saveEntry() fills in the real one.
    return JournalEntry(0, contentBuffer, static_cast<Mood>(moodChoice), currentTimeString());
}

void JournalContainer::clearEditor()
{
    contentBuffer[0] = '\0';
}

void JournalContainer::drawEntry(const JournalEntry& entry)
{
    //The mood is a colour as much as a word, so it carries at a glance.
    const ImVec4 tint = (entry.mood == Mood::Happy) ? theme::success
                        : (entry.mood == Mood::Sad) ? theme::warning
                                                    : theme::textMuted;
    theme::badge(moodToString(entry.mood).c_str(), tint);

    if (!entry.content.empty())
    {
        ImGui::TextWrapped("%s", entry.content.c_str());
    }

    theme::subtleText("%s", relativeDay(entry.time).c_str());
}

void JournalContainer::drawSummary()
{
    const std::vector<JournalEntry>& entries = getEntryCon();
    if (entries.empty())
    {
        return;
    }

    const std::string today = todayDate();

    int thisWeek = 0;
    int happy = 0;
    int sad = 0;
    int daysWritten = 0;
    std::string previousDate;

    //Sorting is not needed to count distinct days here: entries come back in
    //insertion order, which for a journal is chronological, so a day is new
    //whenever it differs from the one before it.
    for (const JournalEntry& entry : entries)
    {
        const std::string date = dateFromStamp(entry.time);
        if (!date.empty())
        {
            const int age = daysBetween(date, today);
            if (age >= 0 && age < 7)
            {
                ++thisWeek;
            }
            if (date != previousDate)
            {
                ++daysWritten;
                previousDate = date;
            }
        }

        if (entry.mood == Mood::Happy)
        {
            ++happy;
        }
        else if (entry.mood == Mood::Sad)
        {
            ++sad;
        }
    }

    const int total = static_cast<int>(entries.size());
    const float width = std::min(240.0f, ImGui::GetContentRegionAvail().x / 4.0f);

    char buffer[32];

    std::snprintf(buffer, sizeof(buffer), "%d", total);
    theme::statTile(buffer, total == 1 ? "entry" : "entries", theme::textPrimary, width,
                    fontHeader);

    std::snprintf(buffer, sizeof(buffer), "%d", thisWeek);
    theme::statTile(buffer, "this week", thisWeek > 0 ? theme::accent : theme::textMuted, width,
                    fontHeader);

    std::snprintf(buffer, sizeof(buffer), "%d", daysWritten);
    theme::statTile(buffer, daysWritten == 1 ? "day written" : "days written", theme::textPrimary,
                    width, fontHeader);

    std::snprintf(buffer, sizeof(buffer), "%d / %d", happy, sad);
    theme::statTile(buffer, "happy / sad", happy >= sad ? theme::success : theme::warning, width,
                    fontHeader);

    //Closes the row of tiles, which each left the cursor mid-line.
    ImGui::NewLine();

    theme::sectionBreak();
}

// ---------------------------------------------------------------------------
// Terminal UI: Journal only, so it is not pushed into EntryFeature
// ---------------------------------------------------------------------------

JournalEntry JournalContainer::createFromUserInput()
{
    std::string content;
    std::cout << std::endl;
    std::cout << "Enter your journal entry (Type 'Done' when finished:)" << std::endl;

    //loop until done typed
    std::string preFetch = ""; //checks what the user typed
    int count = 0;
    int len = 0;
    while (preFetch != "done" && preFetch != "Done")
    {
        std::cout << ">";
        std::getline(std::cin, preFetch);
        if (preFetch != "done" && preFetch != "Done")
        {
            if (count == 0)
            {
                content += preFetch;
                count++;
                continue;
            }
            len += static_cast<int>(preFetch.length());
            if (len > 15)
            {
                content += '\n';
                len = 0;
            }
            else
            {
                content += " ";
            }
            content += preFetch;
        }
    }

    std::cout << "Select your mood:\n";
    std::cout << "1) Happy\n2) Neutral\n3) Sad\n";
    int choice = getValidatedInt("Choice:\n>", 1, 3);

    Mood mood;
    switch (choice)
    {
        case 1: mood = Mood::Happy; break;
        case 2: mood = Mood::Neutral; break;
        case 3: mood = Mood::Sad; break;
        default: mood = Mood::Neutral; break; // fallback if they type something invalid
    }

    //id 0 means "not saved yet" -- saveEntry() fills in the real one.
    return JournalEntry(0, content, mood, currentTimeString());
}

void JournalContainer::menu()
{
    int choice = 0;
    do
    {
        std::cout << std::endl;
        std::cout << "-----Welcome to Your Journal-----" << std::endl;
        std::cout << "(1) Write an entry" << std::endl;
        std::cout << "(2) Display Entries" << std::endl;
        std::cout << "(9) Back" << std::endl;

        choice = getValidatedInt(">", 1, 9);

        if (choice == 1)
        {
            JournalEntry entry = createFromUserInput();
            if (saveEntry(entry))
            {
                addEntry(entry);
            }
        }
        else if (choice == 2)
        {
            this->displayEntries();
        }

    } while (choice != 9);
}

void JournalContainer::displayEntries()
{
    //display entry 1;
    //ask user to advance to entry 2, 3 etc
    //ask user to search by id

    //if vector empty go back to menu()
    if (getEntryCon().empty())
    {
        std::cout << std::endl;
        std::cout << "No Journal Entries Yet." << std::endl;
        std::cout << std::endl;
        return;
    }

    int i = -1;
    //loop through entries
    do
    {
        //display entry, then ask to either view the next entry,
        //edit the current, or search for the next entry

        i++;
        getEntryCon()[i].display();
        std::cout << std::endl;
        std::cout << "Would you like to:" << std::endl;
        std::cout << "(1) View Next Entry" << std::endl;
        std::cout << "(2) Write an Entry" << std::endl;
        std::cout << "(3) Search For an Entry" << std::endl;
        std::cout << "(4) Edit Current Entry" << std::endl;
        std::cout << "(5) Exit Entries" << std::endl;
        int userInput = getValidatedInt(">", 1, 5);

        if (userInput == 1)
        {
            if (i == getEntryConSize() - 1)
            {
                std::cout << std::endl;
                std::cout << "No More Entries Remaining." << std::endl;
                std::cout << std::endl;
            }
            continue;
        }
        else if (userInput == 2)
        {
            JournalEntry entry = createFromUserInput();
            if (saveEntry(entry))
            {
                addEntry(entry);
            }
        }
        else if (userInput == 5)
        {
            return;
        }

        //inputHandler()

        //getEntryConSize() returns int: comparing i against the unsigned
        //size() directly made the comparison wrap.
    } while (i < getEntryConSize() - 1);
}
