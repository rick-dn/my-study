// =====================================================================
// TASK P11: DRILL 2: in and out of functions
// =====================================================================
//
// Same idea as drill 1: everything is written except ONE line per
// station. That line may be a parameter, a call, a processing step, a
// return type or a return value. Expected output is in the comments.
//
// TOOLBOX: PARAMETERS (what the function receives)
//   void f(Gps g)          a COPY: changes stay inside f
//   void f(Gps& g)         the caller's object: f CAN change it; never null
//   void f(const Gps& g)   the caller's object, read-only, no copy
//   void f(Gps* g)         an address: f can change it; MAY be nullptr
//   void f(const Gps* g)   an address, read-only; may be nullptr
//
// TOOLBOX: CALLING (the PARAMETER type decides what you write)
//   f takes Gps / Gps& / const Gps&   ->  f(x)      just the variable
//   f takes Gps* / const Gps*         ->  f(&x)     its address
//   you hold a pointer p, f takes &   ->  f(*p)     dereference first
//   you hold a pointer p, f takes *   ->  f(p)      pass it straight on
//
// TOOLBOX: RETURNING (what the caller gets back)
//   Gps f()          a copy (always safe)
//   Gps& f()         the original object: caller can change it
//   const Gps& f()   the original object, read-only
//   const Gps* f()   an address, or nullptr meaning "not found"
//   (Never return a reference or pointer to a LOCAL: pointers_9.)
//
// AUTO-CHECKS at the very bottom of the file stop the build with a
// "STATION N: ..." message if a type gives the right output but breaks
// a requirement. Try first, read them last.
//
// QUESTION: at station 7 you hold a pointer but the function wants a
//           reference. What would happen if `found` were nullptr?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_11.cpp -o pointers_11
// =====================================================================

#include <iostream>
#include <string>
#include <vector>
#include <type_traits>   // used by the auto-checks only

struct Gps
{
    std::string name;
    int sats;
};

// ---- STATION 1: parameter -------------------------------------------
// Requirement: printGps only READS the Gps. It must not copy it and
// must not be able to change it.
void printGps(const Gps &g)
{
    std::cout << g.name << " " << g.sats << " sats\n";
}

// ---- STATION 2: call (in main) --------------------------------------
// Given: adds 2 sats to whatever g points at (if anything).
void boostSats(Gps* g)
{
    if (g != nullptr) { g->sats += 2; }
}

// ---- STATION 3: parameter -------------------------------------------
// Requirement: resetSats must change the CALLER's Gps, and it must be
// impossible to call it with "nothing" (nullptr). Uses . on g.
void resetSats(Gps &g)
{
    g.sats = 0;
}

// ---- STATION 4: processing step -------------------------------------
// Requirement: if g points at something AND it has fewer than 6 sats,
// set its sats to 0. Must be safe when g is nullptr.
void zeroIfLow(Gps* g)
{
    if (g != nullptr && g->sats < 6) g->sats = 0;
}

// ---- STATION 5: return type -----------------------------------------
// Requirement: return the stronger GPS ITSELF (not a copy), so the
// caller can change it through the result.
/* TODO (1 word-ish): return type */ 
Gps& strongest(Gps& a, Gps& b)
{
    if (a.sats > b.sats) { return a; }
    return b;
}

// ---- STATION 6: return value ----------------------------------------
// Requirement: return the address of the Gps with this name, or
// "nothing" if no Gps has that name.
const Gps* findByName(const std::vector<Gps>& fleet, const std::string& name)
{
    for (const Gps& g : fleet)
    {
        if (g.name == name) { return &g; }
    }
    return nullptr;
}

int main()
{
    Gps primary{"u-blox", 4};
    Gps backup{"DroneCAN", 14};
    Gps weak{"Here3", 3};

    std::cout << "1. ";
    printGps(primary);                         // expect: u-blox 4 sats

    // STATION 2: call boostSats on primary
    // TODO (1 line)
    boostSats(&primary);


    std::cout << "2. ";
    printGps(primary);                         // expect: u-blox 6 sats

    resetSats(primary);
    std::cout << "3. ";
    printGps(primary);                         // expect: u-blox 0 sats

    zeroIfLow(nullptr);                        // must not crash
    zeroIfLow(&backup);                        // 14 sats: not low
    zeroIfLow(&weak);                          // 3 sats: low
    std::cout << "4. ";
    printGps(backup);                          // expect: DroneCAN 14 sats
    std::cout << "4. ";
    printGps(weak);                            // expect: Here3 0 sats

    strongest(primary, backup).sats = 20;      // change the winner directly
    std::cout << "5. ";
    printGps(backup);                          // expect: DroneCAN 20 sats

    std::vector<Gps> fleet = {primary, backup, {"NEO-M9", 9}};
    const Gps* found   = findByName(fleet, "NEO-M9");
    const Gps* missing = findByName(fleet, "ZED-F9P");
    std::cout << "6. missing is ";
    if (missing == nullptr) { std::cout << "nullptr\n"; }  // expect: nullptr
    else                    { std::cout << "NOT nullptr\n"; }

    // STATION 7: call printGps with the Gps that `found` points at
    std::cout << "7. ";
    // TODO (1 line)                           // expect: NEO-M9 9 sats
    printGps(*found);
    return 0;
}

// =====================================================================
// AUTO-CHECKS (don't edit). A failing check stops the build and prints
// its message. Stations 2, 4, 6 and 7 are checked by the output instead.
// =====================================================================
template <typename F> struct Sig;
template <typename R, typename A, typename... Rest>
struct Sig<R (*)(A, Rest...)> { using Ret = R; using Arg1 = A; };
template <typename F> using RetOf  = typename Sig<F>::Ret;
template <typename F> using Arg1Of = typename Sig<F>::Arg1;

static_assert(std::is_lvalue_reference_v<Arg1Of<decltype(&printGps)>>,
              "STATION 1: printGps must not copy the Gps");
static_assert(std::is_const_v<std::remove_reference_t<Arg1Of<decltype(&printGps)>>>,
              "STATION 1: printGps must not be able to change the Gps");
static_assert(std::is_lvalue_reference_v<Arg1Of<decltype(&resetSats)>>,
              "STATION 3: resetSats must change the CALLER's Gps, and can't take nullptr");
static_assert(std::is_lvalue_reference_v<RetOf<decltype(&strongest)>>,
              "STATION 5: strongest must return the original Gps, not a copy");
static_assert(!std::is_const_v<std::remove_reference_t<RetOf<decltype(&strongest)>>>,
              "STATION 5: the caller must be able to change the returned Gps");

// ANSWER:
