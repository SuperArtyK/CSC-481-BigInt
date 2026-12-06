#include <iostream>
#include "bigint/bigint.hpp"


#include <cinttypes>
#include <cstdint>
#include <cstdlib>
#include <float.h>
#include <exception>
#include <iostream>
#include <map>
#include <regex>
#include <string>
#include <string_view>


using std::cout;
using std::endl;
using std::cin;

int main() {
	BigInt a("100");
	BigInt b("3");
	cout << "Decimal:    " << a.toStringDec() << NLC;
	cout << "Scientific: " << a.toStringSci(20, true) << NLC;
	cout << "Default:    " << a.toString() << NLC;
	cout << "ostream<<:  " << a << NLC;
	cout << "less:  " << ( a < 1234567890.0f ) << NLC;
	cout << "equal:  " << ( a == b ) << NLC;
	cout << "greater:  " << ( a > b ) << NLC;
	cout << "greater (self):  " << ( a > a ) << NLC;

	while (true){
		const BigInt ValueA = a;
		const BigInt ValueB = b;

		int choice;

		//7 is buggy due to rapid long division triggering debug repeatedly
		cout << "Choose an operation:\n"
			 << "1. a + b\n"
			 << "2. a += a\n"
			 << "3. a - b\n"
			 << "4. a -= a\n"
			 << "5. a * b\n"
			 << "6. a *= a\n"
			 << "7. a / b\n"
			 << "8. a /= a\n"
			 << "Enter choice (1-8): ";

		cin >> choice;

		try {
			switch (choice) {
				case 1:
					cout << "a+b: " << (ValueA + ValueB) << NLC;
					break;
				case 2: {
					BigInt temp = ValueA;
					cout << "a+=a (self): " << (temp += temp) << NLC;
					break;
				}
				case 3:
					cout << "a-b: " << (ValueA - ValueB) << NLC;
					break;
				case 4: {
					BigInt temp = ValueA;
					cout << "a-=a (self): " << (temp -= temp) << NLC;
					break;
				}
				case 5:
					cout << "a*b: " << (ValueA * ValueB) << NLC;
					break;
				case 6: {
					BigInt temp = ValueA;
					cout << "a*=a (self): " << (temp *= temp) << NLC;
					break;
				}
				case 7:
					cout << "a/b: " << (ValueA / ValueB) << NLC;
					break;
				case 8: {
					BigInt temp = ValueA;
					cout << "a/=a (self): " << (temp /= temp) << NLC;
					break;
				}
				default:
					cout << "Invalid choice." << NLC;
					break;
			}
		} catch (const std::domain_error& error) {
			cout << error.what() << NLC;
		}
	}
}