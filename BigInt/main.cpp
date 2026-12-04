#include <iostream>
#include "bigint/bigint.hpp"

#include <cinttypes>
#include <cstdint>
#include <cstdlib>
#include <float.h>

using std::cout;
using std::endl;
using std::cin;

int main() {
	BigInt a("573489573434579539348955466763565757856678675674565675675477567567734959346534734957349534589348957");
	BigInt b("874458734632648723643286748326487326478326478236487324623674326487236432784327846328746238746328764");
	cout << "Decimal:    " << a.toStringDec() << NLC;
	cout << "Scientific: " << a.toStringSci(20, true) << NLC;
	cout << "Default:    " << a.toString() << NLC;
	cout << "ostream<<:  " << a << NLC;
	//cout << "a*a: " << (a*b).toStringDec() << NLC;
	//cout << "a*=a: " << (a*=a).toStringDec() << NLC;
	//cout << "a+b: " << (a+b).toStringDec() << NLC;
	//cout << "b+=b: " << (b+=b).toStringDec() << NLC;
	//cout << "a-b: " << (a-b).toStringDec() << NLC;
	//cout << "a-=a: " << (a-=a).toStringDec() << NLC;
	int repetitions = 5;
	for (int i = 0; i < repetitions; i++) {
		cout << "Enter the number (" << i + 1 << " out of " << repetitions << "): ";
		cin >> a;
		if (cin.fail()) {
			cout << "Wrong input, bigint could not be parsed" << NLC;
			std::cin.clear();
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		}
		else {
			cout << "Inputted bigint: " << a << NLC;
		}
	}


	return 0;
}
