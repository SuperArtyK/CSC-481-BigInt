#include <iostream>

#include "bigint/bigint_math.hpp"

int main() {
    std::cout << "Hello from BigInt_Math!\n";
    std::cout << bigint::log(bigint::pow(14,3) ,14)<<NLC;
    
    
    return 0;
}
