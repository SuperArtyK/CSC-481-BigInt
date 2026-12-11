#include <iostream>

#include "bigint/bigint_math.hpp"

int main() {
    std::cout << "Hello from BigInt_Math!\n";
    std::cout << bigint::factorial(5)<<NLC;
    std::deque<limb_t> a;
    std::cout <<a.max_size()<<NLC;
    
    
    
    return 0;
}
