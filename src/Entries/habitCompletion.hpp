#pragma once
#include <string>

/*
    HabitCompletion
    One habit, ticked off on one day. A habit has many of these -- this is what
    makes tracking across multiple days possible rather than storing a single
    counter that loses its history.

    Note this does NOT inherit Entry. Entry carries 'content' and 'time', and a
    completion has neither; all Table<T> actually requires of a type is an 'id'
    member it can write the new rowid into. Inheriting Entry here would have
    meant two always-empty columns in every row.
*/
struct HabitCompletion
{
    int id = 0;

    //The HabitEntry this belongs to, by its database id.
    int habitId = 0;

    //The day it was completed, as YYYY-MM-DD.
    std::string doneOn;

    HabitCompletion() = default;
    HabitCompletion(int id, int habitId, std::string doneOn):
        id(id),
        habitId(habitId),
        doneOn(std::move(doneOn))
    {}
};
