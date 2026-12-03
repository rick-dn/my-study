// =====================================================================
// TASK P7: const member functions
// =====================================================================
//
// CONCEPT: a member function can be marked const by writing `const`
// AFTER its parameter list:
//
//   double volts() const { return volts_; }
//
// That's a promise: "calling this does not change the object". The
// compiler enforces it: inside a const member function you can't modify
// any member variable.
//
// Why it matters: when you hold an object through a const reference
// (like pointers_5's `const std::vector<double>&`), you may ONLY call its
// const member functions. That's exactly how vector's size() works:
// it's declared const, so you can call it on a const vector.
// push_back() isn't, so you can't.
//
// (A class is a struct whose members are private by default. Code
// outside the class can't touch volts_ directly, only through the
// public functions.)
//
// YOUR JOB (4 lines):
//   1. Add a public getter volts() that returns volts_, marked const.
//   2. Add a public isLow() that returns true if volts_ < 14.0, marked
//      const.
//   3. In main(): drain 1.5 V from pack, then call report(pack) again.
//
// EXPERIMENT: (a) remove `const` from volts() and rebuild. Where is the
//                 error, and why there?
//             (b) put it back, then inside isLow() add `volts_ = 0;`.
//                 What does the compiler say?
//
// QUESTION: drain() is NOT const. Could you call it inside report()?
//           Why is that a good thing?
//
// Build: g++ -std=c++17 -Wall -Wextra pointers_7.cpp -o pointers_7
// =====================================================================

#include <iostream>

class Battery
{
public:
    Battery(double volts) : volts_(volts) {}


    // TODO (1 line): volts() getter, marked const
    double volts() const { return this->volts_;}

    // TODO (1 line): isLow(), marked const
    bool isLow() const { 
        if (this->volts_ < 14.0){
            return true;
        }
        else{
            return false;
        }
        }

    // Changes the object, so this one is NOT const.
    void drain(double dv) { volts_ -= dv; }

private:
    double volts_;
};

// Takes the battery by const reference: it can look, not touch.
void report(const Battery& b)
{
    std::cout << "battery: " << b.volts() << " V";
    if (b.isLow())
    {
        std::cout << "  LOW - return to launch";
    }
    std::cout << "\n";
}

int main()
{
    Battery pack(15.2);   // a 4S LiPo, fairly full
    report(pack);

    // TODO (2 lines): drain 1.5 V from pack, then report again
    pack.drain(1.5);
    report(pack);

    return 0;
}

// ANSWER:
