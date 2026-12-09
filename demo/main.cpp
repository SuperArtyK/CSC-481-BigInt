#include "bigint/demo_accessors.hpp"
#include <exception>
#include <iostream>
#include <regex>
#include <bigint/bigint.hpp>
int main(){
    Calculator calc;
    std::string equation;
    std::size_t precision;
    bool pad;

    while (true)
    {
        std::cout << "Enter an equation: " << std::flush;
        if (!std::getline(std::cin, equation))
        {
            break;
        }

        if (exitCommand(equation)) {
            break;
        }

        if (std::smatch factorialParts; std::regex_match(equation, factorialParts, factorialFormat))
        {
            try {
                BigInt result = calc.factorialHandle(factorialParts[1].str());
                std::cout << equation << " = " << result.toStringDec() << std::endl;
            }
            catch (const std::exception& error) {
                std::cout << "ERROR: " << error.what() << std::endl;
            }
            continue;
        }

        std::string varName;
        if (showVar(equation,varName)) {
            try
            {
                std::cout <<  varName << " = " << calc.getVariable(varName) << std::endl;
            }
            catch (const std::exception& error)
            {
                std::cout << "ERROR:" << error.what() << std::endl;
            }
            continue;
        }

        if (dumpVars(equation))
        {
            calc.dumpVars();
            continue;
        }

        //@showDigits uses the same code for @show because it essentially does the same thing but uses toSt
        if (showDigits(equation, varName))
        {
            try
            {
                BigInt value = calc.getVariable(varName);
                //std::cout << varName << "=" << value << std::endl;
                std::cout << varName << " = "  << value.toStringDec() << std::endl;

            }
            catch (const std::exception& error)
            {
                std::cout << "ERROR:" << error.what() << std::endl;
            }
            continue;
        }
        try {
            if (showScientific(equation, varName, precision, pad)) {
                BigInt value = calc.getVariable(varName);

                std::cout << varName << " = " << value.toStringSci(precision, pad)<< std::endl;

                continue;
            }
        }
        catch (const std::exception& error) {
            std::cout << "ERROR: " << error.what() << std::endl;
            continue;
        }

        std::smatch parts;
        if (std::regex_match(equation, parts, format))
        {
            std::string num1 = parts[1].str();
            char op = parts[2].str()[0];
            std::string num2 = parts[3].str();

            try {
                if (op == '=' && !std::regex_match(num1, std::regex(R"([a-zA-Z][a-zA-Z0-9]*)"))) {
                    throw std::invalid_argument("Invalid assignment variable");
                }
                BigInt result = calc.operationHandle(num1, op, num2);
                if (op == '=') {
                    std::cout << num1 << " = " << result << std::endl;
                }
                else {
                    std::cout << "ans = " << result << std::endl;
                }
            }
            catch (const std::exception& error) {
                std::cout << "ERROR: " << error.what() << std::endl;
            }
            continue;
        }

        // Handle standalone literals, unary expressions,and bare variable references
        try {
            BigInt result = calc.evaluate(equation);

            std::cout << "ans = " << result << std::endl;
        }
        catch (const std::exception& error) {
            std::cout << "ERROR:" << error.what() << std::endl;
        }
    }
    return 0;
}
