#ifndef DEMO_ACCESSORS_HPP
#define DEMO_ACCESSORS_HPP

#include "bigint/bigint.hpp"
#include <string>
#include <regex>
#include <map>

//filter through allowed symbols
inline const std::regex format(R"(^\s*([+-]?(?:[a-zA-Z][a-zA-Z0-9]*|\d+(?:\.\d*)?|\.\d+))\s*([+*%/=-])\s*([+-]?(?:[a-zA-Z][a-zA-Z0-9]*|\d+(?:\.\d*)?|\.\d+))\s*$)");
inline const std::regex factorialFormat(R"(^\s*([+-]?(?:[a-zA-Z][a-zA-Z0-9]*|\d+))\s*!\s*$)");

bool exitCommand(const std::string& equation);
bool showVar(const std::string& equation, std::string& varName);
bool dumpVars(const std::string& equation);
bool showDigits(const std::string& equation, std::string& varName);
bool showScientific(const std::string& equation, std::string& varName, std::size_t& givenPrecision, bool& pad);

class Calculator {
private:
    BigInt ans, value, left, right;
    std::string varString;
    std::map<std::string, BigInt> customVars;


public:
    Calculator();
    BigInt operationHandle(const std::string& num1, char op, const std::string& num2);
    BigInt factorialHandle(const std::string& operand);
    BigInt evaluate(const std::string& expression);
    BigInt getVariable(const std::string& name) const;
    void dumpVars() const;
};

#endif
