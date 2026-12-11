#include "bigint/demo_accessors.hpp"
#include "bigint/bigint_math.hpp"
#include <sstream>
#include <string>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <limits>
#include <regex>

Calculator::Calculator() : ans(0) {}

bool exitCommand(const std::string& equation) {
    static const std::regex exit_pattern(R"(\s*@exit\s*)", std::regex_constants::icase);
    return std::regex_match(equation, exit_pattern);
}

bool showVar(const std::string& equation, std::string& varName) {
    static const std::regex showVar_pattern(R"(\s*@show[ \t]+([a-zA-Z0-9]*)\s*)", std::regex_constants::icase);
    std::smatch match;
    if (std::regex_match(equation, match, showVar_pattern)) {
        varName = match[1].str();
        return true;
    }
    return false;
}
static std::string normalizeName(const std::string& name)
{
    std::string normalized = name;

    std::transform(
        normalized.begin(),
        normalized.end(),
        normalized.begin(),
        [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        }
    );

    return normalized;
}

bool showDigits(const std::string& equation, std::string& varName) {
    static const std::regex showDigits_pattern(R"(\s*@showdigits[ \t]+([a-zA-Z0-9]*)\s*)", std::regex_constants::icase);
    std::smatch match;
    // Uses the same code for @show because it essentially does the same thing but uses toStringDec() in main to display the variable in its unrounded exact decimal value.
    if (std::regex_match(equation, match, showDigits_pattern)) {
        varName = match[1].str();
        return true;
    }
    return false;
}

bool showScientific(const std::string& equation, std::string& varName, std::size_t& givenPrecision,bool& pad) {
    // Check whether this is an @showscientific command.
    static const std::regex commandStart(R"(^\s*@showscientific(?:\s|$))",std::regex_constants::icase);

    if (!std::regex_search(equation, commandStart)) {
        return false;
    }
    // Checks for identifier, precision and pad pieces
    static const std::regex scientificPattern(
        R"(^\s*@showscientific\s+([a-zA-Z_][a-zA-Z0-9_]*)(?:\s+([0-9]+))?(?:\s+(pad))?\s*$)",std::regex_constants::icase);

    std::smatch match;

    if (!std::regex_match(equation, match, scientificPattern)) {
        throw std::invalid_argument("Invalid @showscientific arguments");
    }

    varName = match[1].str();
    givenPrecision = 20;
    pad = false;

    // Process an optional precision argument.
    if (match[2].matched) {
        const std::string precisionText = match[2].str();
        std::size_t precision = 0;

        // Convert the digits while checking for overflow.
        for (char digit : precisionText) {
            std::size_t value = digit - '0';

            if (precision >
                (std::numeric_limits<std::size_t>::max() - value) / 10) {
                throw std::out_of_range("Precision is too large");
                }

            precision = precision * 10 + value;
        }

        if (precision == 0) {
            throw std::invalid_argument("Precision must be greater than zero");
        }
        givenPrecision = precision;
    }
    // Process the optional pad argument.
    if (match[3].matched) {
        pad = true;
    }
    return true;
}

bool dumpVars(const std::string& equation) {
    static const std::regex dumpVars_pattern(R"(\s*@dumpvars\s*)", std::regex_constants::icase);
    return std::regex_match(equation, dumpVars_pattern);
}

void Calculator::dumpVars() const {
    //Prints ans first by checking if ans exist if not print ans = 0.
        std::cout << "ans = " << ans << std::endl;

    for (const std::pair<const std::string, BigInt>& entry : customVars) {
        //Prints other vars besides ans since that was printed first already.
        if (entry.first != "ans") {
            std::cout << entry.first << " = " << entry.second << std::endl;
        }
    }
}

//filter through allowed symbols
static BigInt parseNumber(const std::string& text) {
    std::istringstream input(text);
    BigInt value;

    input >> value;

    if (!input)
    {
        throw std::invalid_argument("Cannot convert " + text + " to a number");
    }
    input >> std::ws;

    if (input.bad()||!input.eof())
    {
        throw std::invalid_argument("Invalid number ");
    }
    return value;
}

static BigInt resolveOperand(const std::string& text, BigInt ans,const std::map<std::string, BigInt>& customVars){
    bool negative = false;
    std::string name = text;

    if (!name.empty() && (name[0] == '-'|| name[0] == '+'))
    {
        negative = (name[0] == '-');
        name = name.substr(1);
    }
    name = normalizeName(name);

    BigInt result;

    if (name == "ans") {
        result = ans;
    }
    else if (customVars.contains(name)) {
        result = customVars.at(name);
    }
    else {
        result = parseNumber(name);
    }

    return negative ? -result : result;
}

BigInt Calculator::evaluate(const std::string& expression){
    BigInt result = resolveOperand(expression, ans, customVars);

    ans = result;

    return result;
}


BigInt Calculator::operationHandle(const std::string& num1, char op, const std::string& num2) {
    if (op == '!') {
        if (!num2.empty()) {
            throw std::invalid_argument("Factorial cannot have a second operand");
        }

        BigInt value = resolveOperand(num1, ans, customVars);
        ans = bigint::factorial(value);
        return ans;
    }

    if (op == '=') {
        std::string normalizedName = normalizeName(num1);

        if (normalizedName == "ans"){
            throw std::invalid_argument("Cannot assign to predefined variable 'ans'");
        }

        if (!num1.empty() && (num1[0] == '+' || num1[0] == '-'))
        {
            throw std::invalid_argument("Invalid assignment variable");
        }

        BigInt assignedvalue = resolveOperand(num2, ans, customVars);

        customVars[normalizedName] = assignedvalue;

        return assignedvalue;
    }

    //catch empty num2 when non-factorial ops used
    if (num2.empty()) {
        throw std::invalid_argument("Missing right operand");
    }

    left = resolveOperand(num1, ans, customVars);
    right = resolveOperand(num2, ans, customVars);

    BigInt result;

    switch (op) {
        case '+': result = left + right; break;
        case '-': result = left - right; break;
        case '*': result = left * right; break;
        case '%': result = left % right; break;
        case '/': result = left / right; break;
        default:
            throw std::invalid_argument("Unrecognized operation");
    }

    ans = result;
    return ans;
}

BigInt Calculator::getVariable(const std::string& name) const{
    std::string normalizedName = normalizeName(name);

    if (normalizedName == "ans"){
        return ans;
    }

    auto it = customVars.find(normalizedName);

    if (it == customVars.end())
    {
        throw std::invalid_argument(
            "Variable " + name + " does not exist"
        );
    }
    return it->second;
}