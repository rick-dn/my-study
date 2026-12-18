// =====================================================================
// TASK P10: DRILL 1: declare the right variable
// =====================================================================
//
// Everything is written for you except ONE declaration per station.
// Read the requirement, choose the right kind of variable, and write it.
// The code after each TODO uses your variable; the expected output is
// in the comments.
//
// TOOLBOX (everything you need is here; the skill is choosing):
//
//   Gps x = y;            a COPY: its own object; changes don't affect y
//   Gps& x = y;           a REFERENCE: another name for y; can change y
//   const Gps& x = y;     a read-only reference: no copy, can't change y
//
//   Gps* p = &y;          a POINTER: holds y's address; can change y;
//                         can be re-pointed; can be nullptr
//   const Gps* p = &y;    pointer to const: can re-point, CAN'T change y
//   Gps* const p = &y;    const pointer: CAN'T re-point, can change y
//   const Gps* const p;   both locked
//
//   Use . on objects and references, -> on pointers.
//
// AUTO-CHECKS: the bottom of main() has compile-time checks. If your
// declaration produces the right output but breaks a requirement, the
// build stops with a message saying which station and why. Try each
// station yourself before reading the checks.
//
// EXPERIMENT: at station 3, add  view.sats = 1;  and read the error.
//
// QUESTION: at which station would a plain copy (Gps x = ...) ALSO give
//           the expected output? Why does the auto-check reject it?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_10.cpp -o pointers_10
// =====================================================================

#include <iostream>
#include <type_traits>   // used by the auto-checks only

struct Gps
{
    const char* name;
    int sats;
};

int main()
{
    Gps primary{"u-blox", 4};
    Gps backup{"DroneCAN", 14};

    // ---- STATION 1: snapshot ----------------------------------------
    // Requirement: an independent copy of primary. Changing snapshot
    // must NOT change primary.
    // TODO (1 line): declare snapshot
    Gps snapshot = primary;

    snapshot.sats = 99;
    std::cout << "1. primary " << primary.sats
              << ", snapshot " << snapshot.sats << "\n";   // expect: primary 4, snapshot 99

    // ---- STATION 2: editor ------------------------------------------
    // Requirement: another NAME for backup (no copy, no address).
    // Changing editor must change backup.
    // TODO (1 line): declare editor
    Gps &editor = backup;

    editor.sats = 15;
    std::cout << "2. backup " << backup.sats << "\n";     // expect: backup 15

    // ---- STATION 3: view --------------------------------------------
    // Requirement: read primary WITHOUT copying it. It must be
    // impossible to change primary through view. Uses . like an object.
    // TODO (1 line): declare view
    Gps const &view = primary;

    std::cout << "3. view sees " << view.sats << " sats\n";  // expect: 4

    // ---- STATION 4: active ------------------------------------------
    // Requirement: starts at primary and can be SWITCHED to backup
    // later. It must be impossible to change either GPS through it.
    // TODO (1 line): declare active
    const Gps *active = &primary;

    std::cout << "4. active " << active->name;
    active = &backup;                                      // the switch
    std::cout << " -> " << active->name << "\n";           // expect: u-blox -> DroneCAN

    // ---- STATION 5: slot --------------------------------------------
    // Requirement: holds primary's address FOREVER (can never be
    // switched to anything else), but primary's data CAN be changed
    // through it.
    // TODO (1 line): declare slot
    Gps* const slot = &primary; 

    slot->sats = 7;
    std::cout << "5. primary now " << primary.sats << "\n";  // expect: 7

    // =================================================================
    // AUTO-CHECKS (don't edit). A failing check stops the build and
    // prints its message.
    // =================================================================
    static_assert(!std::is_reference_v<decltype(snapshot)> &&
                  !std::is_pointer_v<decltype(snapshot)>,
                  "STATION 1: snapshot must be its own object, not a reference or pointer");
    static_assert(std::is_lvalue_reference_v<decltype(editor)>,
                  "STATION 2: editor must be another name for backup, not a copy");
    static_assert(std::is_lvalue_reference_v<decltype(view)>,
                  "STATION 3: view must not be a copy");
    static_assert(std::is_const_v<std::remove_reference_t<decltype(view)>>,
                  "STATION 3: it must be impossible to change primary through view");
    static_assert(std::is_const_v<std::remove_pointer_t<decltype(active)>>,
                  "STATION 4: it must be impossible to change a GPS through active");
    static_assert(std::is_const_v<decltype(slot)>,
                  "STATION 5: slot must never be able to switch to another address");

    return 0;
}

// ANSWER:
