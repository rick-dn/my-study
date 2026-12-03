//
// Created by udl on 30/03/2026.
//

#include <iostream>
#include <vector>

// copy expensive
// int main() {
//     std::vector<int> a = {1, 2, 3, 4, 5};
//     std::vector<int> b = a; // copy — expensive
//     std::cout << a.size() << std::endl; // a still valid
//     return 0;
// }

int main() {
    std::vector<int> a = {1, 2, 3, 4, 5};
    std::vector<int> b = std::move(a);
    std::cout << a.size() << std::endl; // a still valid
    return 0;
}


