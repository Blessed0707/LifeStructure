#pragma once
#include "feature.hpp"
#include "table.hpp"
#include "theme.hpp"
#include <string>
#include <vector>

/*
    EntryFeature<T>
    A screen that lists a table of entries and adds to it.

    GoalContainer and JournalContainer were the same screen twice: a heading, an
    editor, a save button, a list and a delete control. Only four things
    actually differed between them, so those four became virtual functions and
    everything else lives here once.

    This is the Template Method pattern: render() below owns the order of the
    steps, and calls into the derived class for the steps that vary. Compare it
    with Feature, which is a pure interface -- it declares everything and
    implements nothing. Both are inheritance, used for different reasons:

        Feature       -- "GuiApp needs to hold you without knowing what you are"
        EntryFeature  -- "you and your sibling share a body, not just a shape"

    A derived class supplies the four hooks under "the parts that differ" and
    gets the rest for free.

    Layout: the list is what you came for, so it is always on screen. Adding is
    behind a single button, and deleting is a control on the record itself
    rather than a form that asks you to type its id.
*/
template <typename T>
class EntryFeature : public Feature
{
public:
    explicit EntryFeature(Table<T>& store) : storage(store) {}

    //Refills the in-memory list from the database.
    bool loadStorage() override { return storage.load(entryContainer); }

    //The fixed skeleton. Derived classes do not override this.
    void render() override;

    const std::vector<T>& getEntryCon() const { return entryContainer; }
    int getEntryConSize() const { return static_cast<int>(entryContainer.size()); }

protected:
    // ---- the parts that differ per feature ----

    //Draws the input widgets. The shared content box lives in contentBuffer;
    //anything else (a name field, mood buttons) is the derived class's own.
    virtual void drawEditor() = 0;

    //Builds an entry from whatever drawEditor() collected. id stays 0 --
    //saveEntry() fills in the real one.
    virtual T buildEntry() const = 0;

    //Resets the input widgets after a successful save.
    virtual void clearEditor() = 0;

    //Draws one entry in the list.
    //Not const: in an immediate-mode GUI, drawing a widget and handling the
    //click on it are the same call, so a row that contains a checkbox has to be
    //able to write. Features that only display their rows simply do not.
    virtual void drawEntry(const T& entry) = 0;

    //Optional band of headline figures between the heading and the list.
    //Default is nothing, so a screen with no numbers worth showing pays no cost.
    virtual void drawSummary() {}

    // ---- wording, kept short ----

    //One line under the heading, or "" for none. Not a tagline -- somewhere to
    //put the day's date or a count that is worth knowing at a glance.
    virtual std::string subtitle() const { return ""; }

    //Singular, lower case: "habit", "goal". Used in the add button and the
    //empty state, so it reads as "New habit" and "No habits yet".
    virtual std::string entryNoun() const { return "entry"; }

    // ---- shared behaviour ----
    void addEntry(const T& entry) { entryContainer.push_back(entry); }

    //Writes the entry to the database and fills in its real id.
    bool saveEntry(T& entry) { return storage.insert(entry); }

    //Removes an entry from the database and, if that worked, from memory.
    //Virtual so a feature with rows in other tables pointing at this one can
    //clean those up first.
    virtual bool deleteEntry(int id);

    //Every entry type has content, so every editor needs this box.
    char contentBuffer[1024] = "";

private:
    std::vector<T> entryContainer;
    Table<T>& storage;

    //The editor is collapsed until asked for, so the screen opens on the list.
    bool showEditor = false;

    //Which record is awaiting delete confirmation; 0 for none. Confirming in
    //place beats a separate form, and beats deleting on one click.
    int pendingDeleteId = 0;

    void drawHeader();
    void drawEditorCard();
    void drawList();

    //Drops the entry with this id from the in-memory list. Ids come from
    //SQLite, so they are matched rather than used as an index.
    bool forgetEntry(int id);
};

template <typename T>
void EntryFeature<T>::render()
{
    drawHeader();

    drawSummary();

    if (showEditor)
    {
        drawEditorCard();
        theme::verticalSpace(4.0f);
    }

    drawList();

    //Room below the last card so it is not flush against the window edge.
    theme::verticalSpace(24.0f);
}

template <typename T>
void EntryFeature<T>::drawHeader()
{
    ImGui::PushFont(fontTitle);
    ImGui::Text("%s", name().c_str());
    ImGui::PopFont();

    //The add button sits on the heading line, at the right edge.
    const std::string addLabel = showEditor ? "Cancel" : "New " + entryNoun();
    const float buttonWidth =
        ImGui::CalcTextSize(addLabel.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0f;

    ImGui::SameLine();
    theme::rightAlign(buttonWidth);

    if (showEditor)
    {
        if (theme::ghostButton(addLabel.c_str()))
        {
            showEditor = false;
        }
    }
    else if (ImGui::Button(addLabel.c_str()))
    {
        showEditor = true;
        pendingDeleteId = 0;
    }

    const std::string sub = subtitle();
    if (!sub.empty())
    {
        theme::mutedText("%s", sub.c_str());
    }

    theme::sectionBreak();
}

template <typename T>
void EntryFeature<T>::drawEditorCard()
{
    theme::cardBegin("##editor");

    drawEditor();

    theme::verticalSpace(6.0f);

    if (ImGui::Button("Save"))
    {
        //buildEntry() returns a finished value, so nothing is ever read from a
        //half-constructed object. Saved before it is stored in memory, because
        //saveEntry() is what assigns the id.
        T entry = buildEntry();
        if (saveEntry(entry))
        {
            addEntry(entry);
            clearEditor();
            showEditor = false;
        }
    }

    theme::cardEnd();
}

template <typename T>
void EntryFeature<T>::drawList()
{
    if (entryContainer.empty())
    {
        theme::mutedText("No %ss yet.", entryNoun().c_str());
        return;
    }

    for (const T& entry : entryContainer)
    {
        //Scopes every widget in the card to this record, so identical labels on
        //different rows are not treated as the same widget.
        ImGui::PushID(entry.id);
        theme::cardBegin("##card");

        drawEntry(entry);

        //Footer: the delete control, right aligned. ItemSpacing already
        //separates it from the row above, so no extra spacer is needed.
        if (pendingDeleteId == entry.id)
        {
            theme::mutedText("Delete this %s?", entryNoun().c_str());
            ImGui::SameLine();
            if (theme::dangerButton("Delete"))
            {
                deleteEntry(entry.id);
                pendingDeleteId = 0;
                //The vector just changed under this loop, so stop iterating it.
                theme::cardEnd();
                ImGui::PopID();
                return;
            }
            ImGui::SameLine();
            if (theme::ghostButton("Keep"))
            {
                pendingDeleteId = 0;
            }
        }
        else
        {
            //No row id on show: it is a database detail, and the record is
            //identified by what it says, not by its number.
            const float removeWidth =
                ImGui::CalcTextSize("Remove").x + ImGui::GetStyle().FramePadding.x * 2.0f;
            theme::rightAlign(removeWidth);

            if (theme::ghostButton("Remove"))
            {
                pendingDeleteId = entry.id;
            }
        }

        theme::cardEnd();
        ImGui::PopID();

        theme::verticalSpace(10.0f);
    }
}

template <typename T>
bool EntryFeature<T>::deleteEntry(int id)
{
    //The database is the source of truth: only drop it from memory if the row
    //was really removed.
    if (!storage.deleteById(id))
    {
        return false;
    }
    forgetEntry(id);
    return true;
}

template <typename T>
bool EntryFeature<T>::forgetEntry(int id)
{
    for (auto it = entryContainer.begin(); it != entryContainer.end(); ++it)
    {
        if (it->id == id)
        {
            entryContainer.erase(it);
            return true;
        }
    }
    return false;
}
