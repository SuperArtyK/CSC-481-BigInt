#include <iostream>
#include "bigint/bigint.hpp"
using std::cin;
using std::cout;




int main() {
    
    BigInt num = 1;
    
    BigInt factAmount = 0;
    
    cout<<"Enter the power of 2 to calculate: ";
    cin>>factAmount;
    
    
    cout<<"Calculating..."<<NLC;
    for (BigInt i = 1; i <= factAmount; i++) {
        num*=i;
    }
    
    
    cout<<NLC<<"factorial of "<<factAmount<<" is: "<<num<<NLC;
    cout<<"Last digits of the number: "<<num.getFirstLimb()<<NLC;
    
    cout<<"Show the full number? Y/n: ";
    char fullnum;
    cin>>fullnum;
    if (fullnum == 'y' || fullnum == 'Y') {
        cout<<NLC<<num.toStringDec()<<NLC;
    }
    
    
    return 0;
}
