#include "app.hpp"
#include "GuiApp.hpp"
#include "goalContainer.hpp"
#include "habitContainer.hpp"
#include "journalContainer.hpp"
#include "storage.hpp"
#include "table.hpp"
#include <iostream>
#include <memory>

void runLifeStructure(const std::string& dbPath)
{
    //Printed so the location is never a mystery -- the database deliberately
    //does not live in the build directory, so it is not where you would look.
    std::cout << "Database: " << dbPath << std::endl;

    //Declaration order matters: the features hold references to the tables, and
    //the tables hold a reference to the database, so the database has to be
    //declared first and therefore destroyed last.
    Storage database(dbPath);
    Table<JournalEntry> journalTable(database.getDB());
    Table<GoalEntry> goalTable(database.getDB());

    //Habits needs two: the definitions, and one row per day completed.
    Table<HabitEntry> habitTable(database.getDB());
    Table<HabitCompletion> habitCompletionTable(database.getDB());

    GuiApp app;
    app.addFeature(std::make_unique<JournalContainer>(journalTable));
    app.addFeature(std::make_unique<GoalContainer>(goalTable));
    app.addFeature(std::make_unique<HabitContainer>(habitTable, habitCompletionTable));

    app.run();
}
