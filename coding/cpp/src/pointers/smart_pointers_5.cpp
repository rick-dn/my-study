// =====================================================================
// TASK S5: DRILL: review (make_shared, shared member, lock)
//                + NEW: breaking an ownership CYCLE with weak_ptr
// =====================================================================
//
// Same format as smart_pointers_4: everything is written except ONE
// line per station. The expected output is in the comments; it is the
// check. Five stations.
//
// TOOLBOX: REVIEW
//   auto p = std::make_shared<T>(args);     shared ownership, counted
//   std::shared_ptr<T> member_;             a member that CO-OWNS
//   auto s = w.lock();                      weak -> usable, or empty
//   p.use_count()                           how many shared_ptrs own it
//
// NEW: the CYCLE
//   In smart_pointers_4 a weak_ptr was an OBSERVER: something that
//   watches without deciding how long the object lives.
//
//   Here is its other job. Suppose two objects need to point at each
//   other: an Fc owns its Sensor, and the Sensor wants a back-pointer
//   so it can report to its Fc. If BOTH links are shared_ptr:
//
//       Fc ---shared---> Sensor
//       Fc <--shared---- Sensor
//
//   then each one holds the other's count at 1 or more, forever. When
//   the last shared_ptr in your code goes away, neither count reaches
//   zero, so NEITHER destructor runs. The memory is never freed and no
//   amount of correct scoping fixes it: the two objects keep each other
//   alive. PART A below shows exactly that.
//
//   The fix: ONE direction of the cycle must not own. The back-pointer,
//   from the owned thing up to its owner, becomes a weak_ptr:
//
//       Fc ---shared---> Sensor
//       Fc <--weak------ Sensor      // no count, no cycle
//
//   Rule of thumb: ownership points DOWN (owner -> owned, shared_ptr),
//   back-pointers point UP (child -> parent, weak_ptr).
//
//   Assigning a weak_ptr is just `w = some_shared_ptr;` -- it reads
//   like a copy, but adds nothing to use_count.
//
// EXPERIMENT: in PART B, change station 1 to a shared_ptr and rerun.
//             The destructor lines at the end of the scope disappear.
//
// QUESTION: in PART A, both counts print 2 while only one shared_ptr
//           to each object exists in main. Where is the second owner of
//           each, and which destructor would have to run first for
//           either count to reach zero?
//
// Build: cmake --build build --target smart_pointers_5
//        ./build/smart_pointers_5
// =====================================================================

#include <iostream>
#include <memory>
#include <string>
#include <utility>

// ---------------------------------------------------------------------
// PART A: the broken version. NOTHING TO DO HERE -- read it, then look
// at what it prints. Both links are shared_ptr.
// ---------------------------------------------------------------------
namespace broken
{

struct Sensor;

struct Fc
{
    explicit Fc(std::string i) : id(std::move(i))
    { std::cout << "  Fc " << id << " created\n"; }
    ~Fc() { std::cout << "  Fc " << id << " destroyed\n"; }

    std::string id;
    std::shared_ptr<Sensor> sensor_;        // Fc owns its Sensor
};

struct Sensor
{
    explicit Sensor(std::string n) : name(std::move(n))
    { std::cout << "  Sensor " << name << " created\n"; }
    ~Sensor() { std::cout << "  Sensor " << name << " destroyed\n"; }

    std::string name;
    std::shared_ptr<Fc> owner_;             // ...and owns its Fc back
};

} // namespace broken

// ---------------------------------------------------------------------
// PART B and C: the fixed version. Your five stations are in here.
// ---------------------------------------------------------------------
namespace fixed
{

struct Fc;

struct Sensor
{
    explicit Sensor(std::string n) : name(std::move(n))
    { std::cout << "  Sensor " << name << " created\n"; }
    ~Sensor() { std::cout << "  Sensor " << name << " destroyed\n"; }

    void report() const;                    // defined below, after Fc

    std::string name;

    // STATION 1: Requirement: a back-pointer to the Fc that owns this
    // sensor. It must NOT keep that Fc alive.
    // TODO (1 line): declare the member owner_
    // std::shared_ptr<Fc> owner_;
    // std::shared_ptr<Fc> fc;
    std::weak_ptr<Fc> owner_;
};

struct Fc
{
    explicit Fc(std::string i) : id(std::move(i))
    { std::cout << "  Fc " << id << " created\n"; }
    ~Fc() { std::cout << "  Fc " << id << " destroyed\n"; }

    std::string id;

    // STATION 2 (review): Requirement: the Fc OWNS its sensor, and that
    // ownership can be shared with other parts of the system.
    // TODO (1 line): declare the member sensor_
    // Sensor sensor_;
    std::shared_ptr<Sensor> sensor_;
};

void Sensor::report() const
{
    // STATION 3 (review): from owner_, get a shared_ptr called fc that
    // is safe to use (it will be empty if the Fc no longer exists).
    // TODO (1 line)
    // std::shared_ptr<Fc> fc = std::make_shared<Fc>(Sensor::owner_);
    auto fc = owner_.lock();

    if (fc) { std::cout << "  " << name << " -> reporting to " << fc->id << "\n"; }
    else    { std::cout << "  " << name << " -> no controller\n"; }
}

} // namespace fixed

int main()
{
    std::cout << "PART A: both links are shared_ptr\n";
    {
        auto fc  = std::make_shared<broken::Fc>("FC-A");     // expect: Fc FC-A created
        auto sen = std::make_shared<broken::Sensor>("baro"); // expect: Sensor baro created

        fc->sensor_ = sen;        // Fc owns the Sensor
        sen->owner_ = fc;         // Sensor owns the Fc  <-- the cycle

        std::cout << "  fc owners: "      << fc.use_count()
                  << ", sensor owners: "  << sen.use_count() << "\n";  // expect: 2 and 2
        std::cout << "  leaving scope\n";
    }
    std::cout << "  ...and nothing was destroyed. That is the leak.\n\n";

    std::cout << "PART B: the back-link is a weak_ptr\n";
    {
        // ---- STATION 4 (review): make_shared ------------------------
        // Requirement: create `fc`, a shared Fc with the id "FC-B".
        // TODO (1 line)
        std::shared_ptr<fixed::Fc> fc = std::make_shared<fixed::Fc>("FC-B");

        fc->sensor_ = std::make_shared<fixed::Sensor>("baro");

        // ---- STATION 5: NEW -----------------------------------------
        // Requirement: tell the sensor who its owner is, using the
        // pointer you have in `fc`, WITHOUT adding another owner.
        // TODO (1 line)
        fc->sensor_->owner_ = fc;


        std::cout << "  fc owners: "     << fc.use_count()
                  << ", sensor owners: " << fc->sensor_.use_count() << "\n"; // expect: 1 and 1

        fc->sensor_->report();          // expect: baro -> reporting to FC-B
        std::cout << "  leaving scope\n";
    }                                   // expect: Fc FC-B destroyed
                                        //         Sensor baro destroyed
    std::cout << "\nPART C: the sensor outlives its controller\n";
    std::shared_ptr<fixed::Sensor> kept;    // NOTHING TO DO in part C
    {
        auto fc = std::make_shared<fixed::Fc>("FC-C");
        fc->sensor_ = std::make_shared<fixed::Sensor>("mag");
        fc->sensor_->owner_ = fc;

        kept = fc->sensor_;             // something else co-owns the sensor
        kept->report();                 // expect: mag -> reporting to FC-C
        std::cout << "  leaving scope\n";
    }                                   // expect: Fc FC-C destroyed
    kept->report();                     // expect: mag -> no controller

    std::cout << "end of main\n";
    return 0;                           // expect: Sensor mag destroyed
}

// ANSWER:
