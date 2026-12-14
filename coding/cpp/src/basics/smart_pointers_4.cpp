// =====================================================================
// TASK S4: DRILL: review + NEW: weak_ptr (watching without owning)
// =====================================================================
//
// Same format as pointers_10/11: everything is written except ONE line
// per station. Expected output is in the comments; it is the check.
//
// TOOLBOX: REVIEW
//   auto p = std::make_shared<T>(args);    shared ownership, counted
//   auto u = std::make_unique<T>(args);    single owner
//   Thing(std::shared_ptr<T> p) : p_(std::move(p)) {}   store a co-owner
//   p.use_count()                          how many shared_ptrs own it
//
// NEW: std::weak_ptr<T>
//   A weak_ptr WATCHES an object owned by shared_ptrs, but does NOT own
//   it: it doesn't add to use_count and doesn't keep the object alive.
//
//   std::weak_ptr<Gps> w = some_shared_ptr;   // watch it
//   std::shared_ptr<Gps> g = w.lock();        // "is it still alive?"
//
//   lock() gives you a temporary shared_ptr: a real one if the object
//   still exists, or an EMPTY one if it has been destroyed. So you
//   always lock(), then check, then use:
//       auto g = w.lock();
//       if (g) { ...use g->... } else { ...it's gone... }
//
//   Use it when something should observe an object but must not decide
//   how long it lives: a health monitor watching a sensor that might be
//   unplugged, a cache, or breaking a cycle where two objects would
//   otherwise own each other forever.
//
// QUESTION: if Monitor stored a shared_ptr instead of a weak_ptr, what
//           would the "owners" line print, and when would the Gps be
//           destroyed?
//
// Build: g++ -std=c++17 -Wall -Wextra smart_pointers_4.cpp -o smart_pointers_4
// =====================================================================

#include <iostream>
#include <memory>
#include <string>
#include <utility>

struct Gps
{
    Gps(std::string n, int s) : name(std::move(n)), sats(s)
    {
        std::cout << "  Gps " << name << " created\n";
    }
    ~Gps() { std::cout << "  Gps " << name << " destroyed\n"; }
    std::string name;
    int sats;
};

struct Esc
{
    explicit Esc(int i) : id(i) {}
    int id;
};

// ---- STATION 1: return value (review: unique_ptr) -------------------
// Requirement: a factory. Build a new Esc with this id on the heap and
// hand sole ownership to the caller.
std::unique_ptr<Esc> makeEsc(int id)
{
    std::unique_ptr<Esc> esc = std::make_unique<Esc>(id);
    
    return esc;
}

// ---- STATION 2: constructor (review: storing a shared_ptr) ----------
// Requirement: Navigator becomes a co-owner of the Gps it's given,
// without an unnecessary extra copy.
class Navigator
{
public:
    Navigator(std::shared_ptr<Gps> gps)
        : gps_(std::move(gps))
    {}

private:
    std::shared_ptr<Gps> gps_;
};

// ---- STATIONS 3 and 4: NEW: weak_ptr --------------------------------
class Monitor
{
public:
    Monitor(const std::shared_ptr<Gps>& gps) : watched_(gps) {}

    void check() const
    {
        // STATION 4: get a temporary shared_ptr called g from watched_
        // (it will be empty if the Gps no longer exists)
        // TODO (1 line)
        std::shared_ptr g = watched_.lock();

        if (g) { std::cout << "  monitor: " << g->name << " ok, "
                           << g->sats << " sats\n"; }
        else   { std::cout << "  monitor: GPS GONE\n"; }
    }

private:
    // STATION 3: Requirement: watch the Gps WITHOUT owning it, so the
    // monitor never keeps it alive.
    // TODO (1 line): declare the member watched_
    std::weak_ptr<Gps> watched_;
};

int main()
{
    auto esc = makeEsc(1);
    std::cout << "esc " << esc->id << "\n";                 // expect: esc 1

    // ---- STATION 5 (review: make_shared) ----------------------------
    // Requirement: create `gps`, a shared Gps named "u-blox" with 12 sats.
    // TODO (1 line)

    std::shared_ptr<Gps> gps = std::make_shared<Gps>("u-blox", 12);

    Monitor mon(gps);
    {
        Navigator nav(gps);
        std::cout << "owners: " << gps.use_count() << "\n";  // expect: owners: 2
        mon.check();                                        // expect: u-blox ok, 12 sats

        gps.reset();                                        // main lets go
        std::cout << "main released its pointer\n";
        mon.check();                                        // expect: u-blox ok (nav still owns it)

        std::cout << "nav going out of scope\n";
    }                                                       // expect: Gps u-blox destroyed
    mon.check();                                            // expect: GPS GONE

    std::cout << "end of main\n";
    return 0;
}

// ANSWER:
