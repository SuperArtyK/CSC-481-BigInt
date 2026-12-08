#include "bigint/demo_accessors.hpp"
#include <string>
#include <iostream>

Calculator::Calculator() : ans(0), hasAnswer(false) {}
#include <algorithm>
#include <cctype>
#include <stdexcept>

Calculator::Calculator() : ans(0){}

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

bool showScientific(const std::string& equation, std::string& varName, std::size_t&givenPrecision, bool& pad) {
    static const std::regex showScientific_pattern(R"(^[ \t]*@showscientific[ \t]+([a-zA-Z_][a-zA-Z0-9_]*)([ \t]+([0-9]+|pad))?([ \t]+(pad))?[ \t]*$)", std::regex_constants::icase);
    std::smatch match;
    std::regex_match(equation, showScientific_pattern);
    if (!std::regex_match(equation, match, showScientific_pattern)) {
        return false;
    }
    //Implement variables
    varName = match[1].str();
    givenPrecision = 20;
    pad = false;

    //Checks for second argument if it exist
    if (match[2].matched) {
        //If pad is in second argument then pad is true
        if (match[2].str() == "pad") {
            pad = true;
        }
        else {
            //If second argument is a number then its a precision #
            givenPrecision = std::stoi(match[2].str());
        }
    }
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
    if (customVars.contains("ans")) {
        std::cout << "ans = " << customVars.at("ans") << std::endl;
    } else {
        std::cout << "ans = " << ans << std::endl;
    }
    for (const std::pair<const std::string, int>& entry : customVars) {
        //Prints other vars besides ans since that was printed first already.
        if (entry.first != "ans") {
            std::cout << entry.first << " = " << entry.second << std::endl;
        }
    }
}

//filter through allowed symbols
static int parseNumber(const std::string& text) {
    try {
        std::size_t charactersRead = 0;
        int value = std::stoi(text, &charactersRead);
        if (charactersRead != text.size()) {
            throw std::invalid_argument("Invalid number");
        }
        return value;
    }
    catch (const std::invalid_argument&) {
        throw std::invalid_argument("Cannot convert '" + text + "' to a number");
    }
    catch (const std::out_of_range&)
    {
        throw std::out_of_range("Number out of range");
    }
}

static int resolveOperand(const std::string& text, int ans,const std::map<std::string, int>& customVars){
    bool negative = false;
    std::string name = text;

    if (!name.empty() && (name[0] == '-'|| name[0] == '+'))
    {
        negative = (name[0] == '-');
        name = name.substr(1);
    }
    name = normalizeName(name);

    int result;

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

int Calculator::evaluate(const std::string& expression){
    int result = resolveOperand(expression, ans, customVars);

    ans = result;

    return result;
}

int Calculator::operationHandle(const std::string& num1, char op, const std::string& num2) {
    if (op == '=') {
        std:: string normalizedName = normalizeName(num1);

        if (normalizedName == "ans"){
            throw std::invalid_argument("Cannot assign to predefined variable 'ans'");
        }

        if (!num1.empty() && (num1[0]== '+'|| num1[0] == '-'))
        {
            throw std::invalid_argument("Invalid assignment variable");
        }

        value =resolveOperand(num2, ans, customVars);

        customVars[normalizedName] = value;

        return value;
    }
    left = resolveOperand(num1, ans, customVars);
    right = resolveOperand(num2, ans, customVars);

    int result;

    switch (op) {
        case '+': result = left + right; break;
        case '-': result = left - right; break;
        case '*': result = left * right; break;
        case '%':
        if (right == 0) {
            throw std::invalid_argument("Cannot divide by zero");
        }
        result = left % right;
        break;
        case '/':
            if (right == 0) {
                throw std::invalid_argument("Cannot divide by zero");
            }
            result = left/right;
            break;
        default:
            throw std::invalid_argument("Unrecognized operation");
    }

    ans = result;
    return ans;
}

int Calculator::getVariable(const std::string& name) const{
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