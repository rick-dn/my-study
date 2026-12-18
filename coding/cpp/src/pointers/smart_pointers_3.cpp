// =====================================================================
// TASK S3: unique_ptr: exactly ONE owner
// =====================================================================
//
// CONCEPT: std::unique_ptr owns a heap object ALONE. No use count.
// When the unique_ptr is destroyed (goes out of scope), the object is
// deleted. You never write delete.
//
//   shared_ptr                       unique_ptr
//   many owners, counts them         one owner, no count
//   copy = one more owner            copy = COMPILE ERROR
//   deleted when count hits 0        deleted when the owner dies
//
// You can't copy a unique_ptr (that would make two owners), but you CAN
// MOVE it: ownership is handed over and the old pointer becomes empty
// (nullptr).
//
//   auto p = std::make_unique<Type>(constructor args);
//   std::unique_ptr<Type> q = std::move(p);   // q owns it, p is empty
//
// unique_ptr is the DEFAULT smart pointer in modern C++. Use shared_ptr
// only when ownership really is shared.
//
// YOUR JOB (5-6 lines), in main():
//   1. Create a unique_ptr<Esc> called `esc` with std::make_unique,
//      passing the id 1.
//   2. Print esc->id.
//   3. Move it into a new unique_ptr<Esc> called `owner`.
//   4. Print "esc is empty" only if esc is now null, then print
//      owner->id.
//   5. Inside the { } block: create a unique_ptr<Esc> called `temp`
//      with id 2.
//
// Watch WHEN each "Esc N destroyed" line appears.
//
// EXPERIMENT: after step 4, add  std::unique_ptr<Esc> copy = owner;
//             Rebuild and read the error. (Then delete the line.)
//
// QUESTION: why does the language forbid copying a unique_ptr? Give one
//           drone example where unique_ptr fits better than shared_ptr.
//
// Build: g++ -std=c++17 -Wall -Wextra smart_pointers_3.cpp -o smart_pointers_3
// =====================================================================

#include <iostream>
#include <memory>    // std::unique_ptr, std::make_unique
#include <utility>   // std::move

// An electronic speed controller: drives one motor.
struct Esc
{
    explicit Esc(int id) : id(id) { std::cout << "  Esc " << id << " created\n"; }
    ~Esc() { std::cout << "  Esc " << id << " destroyed\n"; }
    int id;
};

int main()
{
    std::cout << "start of main\n";

    // TODO 1 (1 line): esc = make_unique<Esc>(1)
    std::unique_ptr<Esc> esc = std::make_unique<Esc>(1);

    // TODO 2 (1 line): print esc->id
    std::cout << esc->id << std::endl; 

    // TODO 3 (1 line): move esc into a new unique_ptr called owner
    auto owner = std::move(esc);

    // TODO 4 (1-2 lines): print "esc is empty" if esc is null; print owner->id
    if (esc == nullptr) std::cout << "esc is null " << owner->id << std::endl;

    {
        // TODO 5 (1 line): temp = make_unique<Esc>(2)
        auto temp = std::make_unique<Esc>(2);
        std::cout << "leaving block\n";
    }

    std::cout << "end of main\n";
    return 0;
}

// ANSWER:
