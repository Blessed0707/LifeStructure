#pragma once
#include "feature.hpp"
#include "table.hpp"
#include "theme.hpp"
#include <string>
#include <vector>

/*
    EntryFeature<T>
    A screen that edits and lists a table of entries.

    GoalContainer and JournalContainer were the same screen twice: a title, an
    editor, a save button, a scrolling list, a delete box and a back button.
    Only four things actually differed between them, so those four became
    virtual functions and everything else lives here once.

    This is the Template Method pattern: render() below owns the order of the
    steps, and calls into the derived class for the steps that vary. Compare it
    with Feature, which is a pure interface -- it declares everything and
    implements nothing. Both are inheritance, used for different reasons:

        Feature       -- "GuiApp needs to hold you without knowing what you are"
        EntryFeature  -- "you and your sibling share a body, not just a shape"

    A derived class supplies the four hooks under "the parts that differ" and
    gets the rest for free.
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

    //Draws one entry in the list. The id line is already drawn by render().
    //Not const: in an immediate-mode GUI, drawing a widget and handling the
    //click on it are the same call, so a row that contains a checkbox has to be
    //able to write. Features that only display their rows simply do not.
    virtual void drawEntry(const T& entry) = 0;

    // ---- wording, with defaults that most features can keep ----
    virtual std::string title() const { return "Welcome To " + name(); }
    virtual std::string subtitle() const { return ""; }
    virtual std::string entryNoun() const { return "Entry"; }

    //Features where the list IS the point (a daily checklist) show it straight
    //away and drop the show/hide button; the write-once features keep theirs.
    virtual bool listAlwaysShown() const { return false; }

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

    //GUI state that every one of these screens needs.
    bool showEntries = false;
    bool showDeleteMenu = false;
    int deleteIdInput = 0;

    //Drops the entry with this id from the in-memory list. Ids come from
    //SQLite, so they are matched rather than used as an index.
    bool forgetEntry(int id);
};

template <typename T>
void EntryFeature<T>::render()
{
    // ---- page heading ----
    ImGui::PushFont(fontTitle);
    ImGui::Text("%s", title().c_str());
    ImGui::PopFont();

    const std::string sub = subtitle();
    if (!sub.empty())
    {
        theme::mutedText("%s", sub.c_str());
    }

    theme::sectionBreak();

    // ---- editor, in a card ----
    //A bordered block groups the inputs and the save button into one object
    //instead of leaving them loose on the page.
    ImGui::BeginChild("##editor", ImVec2(0, 0),
                      ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY);

    drawEditor();

    theme::verticalSpace(4.0f);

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
        }
    }

    ImGui::EndChild();

    theme::verticalSpace(16.0f);

    // ---- list heading, with a count and the show/hide control ----
    ImGui::PushFont(fontHeader);
    ImGui::Text("%s", name().c_str());
    ImGui::PopFont();

    ImGui::SameLine();
    theme::mutedText("(%d)", getEntryConSize());

    if (!listAlwaysShown())
    {
        ImGui::SameLine();
        if (ImGui::SmallButton(showEntries ? "Hide" : "Show"))
        {
            showEntries = !showEntries;
        }
    }

    theme::verticalSpace(6.0f);

    if (showEntries || listAlwaysShown())
    {
        if (entryContainer.empty())
        {
            theme::mutedText("Nothing here yet. Add your first %s above.",
                             entryNoun().c_str());
        }

        for (const T& entry : entryContainer)
        {
            //Each entry is its own card, so rows read as separate objects
            //rather than one wall of text divided by lines.
            ImGui::PushID(entry.id);
            ImGui::BeginChild("##entry", ImVec2(0, 0),
                              ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY);

            //entry.id is the database id, so it is shown as-is and can be typed
            //straight into the delete box below.
            theme::mutedText("%s #%d", entryNoun().c_str(), entry.id);
            drawEntry(entry);

            ImGui::EndChild();
            ImGui::PopID();

            theme::verticalSpace(8.0f);
        }
    }

    // ---- delete ----
    theme::verticalSpace(8.0f);

    if (ImGui::SmallButton(showDeleteMenu ? "Cancel delete" : "Delete a record"))
    {
        showDeleteMenu = !showDeleteMenu;
    }

    if (showDeleteMenu)
    {
        theme::verticalSpace(4.0f);
        ImGui::BeginChild("##delete", ImVec2(0, 0),
                          ImGuiChildFlags_Border | ImGuiChildFlags_AutoResizeY);

        theme::mutedText("Deleting cannot be undone.");

        ImGui::SetNextItemWidth(160.0f);
        ImGui::InputInt("ID to delete", &deleteIdInput);

        if (ImGui::Button("Delete"))
        {
            deleteEntry(deleteIdInput);
            showDeleteMenu = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("Keep it"))
        {
            showDeleteMenu = false;
        }

        ImGui::EndChild();
    }

    //Breathing room at the bottom so the last card is not flush against the edge.
    theme::verticalSpace(24.0f);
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
