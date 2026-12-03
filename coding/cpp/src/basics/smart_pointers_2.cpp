// =====================================================================
// TASK S2: Sharing one object between classes
// =====================================================================
//
// CONCEPT: the real use of shared_ptr is several OBJECTS co-owning one
// resource. Here a Navigator and a Logger both hold the same Gps. The
// Gps stays alive as long as ANY of them still holds it, even after
// main() lets go of its own pointer.
//
// The standard way to store a shared_ptr passed to a constructor:
// take it BY VALUE, then std::move it into the member:
//
//   Thing(std::shared_ptr<Gps> gps) : gps_(std::move(gps)) {}
//
// By value: the caller's copy makes this object an owner (+1).
// std::move: hands that copy to the member without another +1.
//
// YOUR JOB (5 lines):
//   1. Navigator's constructor: initialise gps_ from the parameter
//      using the : list and std::move.
//   2. Logger's constructor: the same.
//   3. In main(): create `gps` with std::make_shared<Gps>().
//   4. In main(): create a Navigator `nav` and a Logger `log`, both
//      given gps (2 lines).
//
// EXPERIMENT: in Navigator's : list, write gps_(gps) instead of
//             gps_(std::move(gps)). Does the final use count change?
//             (Then put std::move back.)
//
// QUESTION: after gps.reset() in main(), the Gps still exists. Which
//           objects keep it alive, and when exactly is it destroyed?
//
// Build: g++ -std=c++17 -Wall -Wextra smart_pointers_2.cpp -o smart_pointers_2
// =====================================================================

#include <iostream>
#include <memory>
#include <utility>   // std::move

struct Gps
{
    Gps()  { std::cout << "  Gps created\n"; }
    ~Gps() { std::cout << "  Gps destroyed\n"; }
    int sats = 12;
};

class Navigator
{
public:
    // TODO (1 line): constructor taking std::shared_ptr<Gps> gps,
    //                storing it in gps_ via the : list and std::move
    Navigator(std::shared_ptr<Gps> gps) : gps_(std::move(gps)) {}

    int sats() const { return gps_->sats; }
    long owners() const { return gps_.use_count(); }

private:
    std::shared_ptr<Gps> gps_;
};

class Logger
{
public:
    // TODO (1 line): same constructor pattern as Navigator
    Logger(std::shared_ptr<Gps> gps) : gps_(std::move(gps)) {}

    void log() const { std::cout << "  log: sats=" << gps_->sats << "\n"; }

private:
    std::shared_ptr<Gps> gps_;
};

int main()
{
    std::cout << "start of main\n";

    // TODO (1 line): create gps with std::make_shared<Gps>()
    std::shared_ptr<Gps> gps = std::make_shared<Gps>();


    // TODO (2 lines): Navigator nav(...);  Logger log(...);  both given gps
    Navigator nav(gps);
    Logger log(gps);

    std::cout << "owners: " << nav.owners() << "\n";   // expect 3

    gps.reset();   // main lets go of ITS pointer (gps is now empty)
    std::cout << "main released its pointer\n";

    std::cout << "owners: " << nav.owners() << "\n";   // expect 2
    std::cout << "nav sees " << nav.sats() << " sats\n";  // still works!
    log.log();

    std::cout << "end of main\n";
    return 0;
}

// ANSWER:
