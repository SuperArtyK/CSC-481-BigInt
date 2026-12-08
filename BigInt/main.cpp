/// @file
/// @brief Playground executable demonstrating BigInt Core operations.

#include <iostream>
#include <string_view>

#include "bigint/bigint.hpp"

using std::cout;

/// @brief Runs representative BigInt Core calculations and displays their results.
/// @return Zero on successful completion.
int main() {
    const BigInt a("123456789012345678901");
    const BigInt b(7);
    const BigInt shiftCount(19);

    const auto print = [](const std::string_view expression,
                          const BigInt& result) {
        cout << expression << " = " << result.toString() << '\n';
    };

    //---------------------Initial values---------------------

    cout << "\n=== Initial values ===\n";

    print("a", a);
    print("b", b);
    print("shiftCount", shiftCount);

    //---------------------Unary arithmetic-------------------

    cout << "\n=== Unary arithmetic ===\n";

    print("+a", +a);
    print("-a", -a);

    BigInt value = a;
    print("value.negate()", value.negate());

    //---------------------Binary arithmetic------------------

    cout << "\n=== Binary arithmetic ===\n";

    print("a + b", a + b);
    print("a - b", a - b);
    print("a * b", a * b);
    print("a / b", a / b);
    print("a % b", a % b);

    //---------------------Compound arithmetic----------------

    cout << "\n=== Compound arithmetic ===\n";

    value = a;
    print("a += b", value += b);

    value = a;
    print("a -= b", value -= b);

    value = a;
    print("a *= b", value *= b);

    value = a;
    print("a /= b", value /= b);

    value = a;
    print("a %= b", value %= b);

    //---------------------Increment and decrement------------

    cout << "\n=== Increment and decrement ===\n";

    value = a;
    print("++value", ++value);

    value = a;
    print("value++ (returned)", value++);
    print("value   (after)", value);

    value = a;
    print("--value", --value);

    value = a;
    print("value-- (returned)", value--);
    print("value   (after)", value);

    //---------------------Binary bit shifts------------------

    cout << "\n=== Binary bit shifts ===\n";

    print("a << shiftCount", a << shiftCount);
    print("a >> shiftCount", a >> shiftCount);

    print("(-a) << shiftCount", (-a) << shiftCount);
    print("(-a) >> shiftCount", (-a) >> shiftCount);

    //---------------------Compound bit shifts----------------

    cout << "\n=== Compound bit shifts ===\n";

    value = a;
    print("a <<= shiftCount", value <<= shiftCount);

    value = a;
    print("a >>= shiftCount", value >>= shiftCount);

    value = -a;
    print("(-a) <<= shiftCount", value <<= shiftCount);

    value = -a;
    print("(-a) >>= shiftCount", value >>= shiftCount);

    //---------------------Native integral operands-----------

    cout << "\n=== Native integral operands ===\n";

    print("a + 42", a + 42);
    print("a - 42", a - 42);
    print("a * 42", a * 42);
    print("a / 42", a / 42);
    print("a % 42", a % 42);

    print("a << 64", a << 64);
    print("a >> 64", a >> 64);

    //---------------------Arithmetic right shift-------------

    cout << "\n=== Arithmetic right shift rounding ===\n";

    print(" 9 >> 1", BigInt(9) >> 1);
    print("-9 >> 1", BigInt(-9) >> 1);
    print("-8 >> 1", BigInt(-8) >> 1);

    //---------------------Arbitrary-precision shift counts---

    cout << "\n=== Huge shift counts ===\n";

    const BigInt hugeCount("1000000000000000000000000000000");

    print("hugeCount", hugeCount);
    print("a >> hugeCount", a >> hugeCount);
    print("(-a) >> hugeCount", (-a) >> hugeCount);
    print("0 << hugeCount", BigInt(0) << hugeCount);
	
    cout << "\n=== Huge shift test ===\n";
    print("hugeCount << 1234", hugeCount << 1234);
	
	value = "16777217";

	const auto approximate = value.toFloat<float>();
	const auto exact = value.toFloatExact<float>();

	cout << std::boolalpha;

	cout << "Approximate conversion: "
		 << approximate.has_value() << '\n';

	cout << "Exact conversion: "
		 << exact.has_value() << '\n';

	if (approximate) {
		cout << "Converted value: "
			 << std::fixed
			 << *approximate << '\n';
	}
	
	BigInt maxDouble(std::numeric_limits<double>::max());

	BigInt excessive = maxDouble + 1;

	cout << maxDouble.toFloat<double>().has_value() << '\n';
	cout << maxDouble.toFloatExact<double>().has_value() << '\n';
	cout << excessive.toFloat<double>().has_value() << '\n';
	
	BigInt dividend("-123456789012345678901");
	BigInt divisor(7);

	const auto [quotient, remainder] =
		dividend.divmod(divisor);

	cout << "Dividend:  " << dividend.toStringDec() << '\n';
	cout << "Divisor:   " << divisor.toStringDec() << '\n';
	cout << "Quotient:  " << quotient.toStringDec() << '\n';
	cout << "Remainder: " << remainder.toStringDec() << '\n';

	cout << std::boolalpha;

	cout << "Quotient correct: "
		 << (quotient == dividend / divisor) << '\n';

	cout << "Remainder correct: "
		 << (remainder == dividend % divisor) << '\n';

	cout << "Identity holds: "
		 << (divisor * quotient + remainder == dividend)
		 << '\n';
	
	
    return 0;
}
