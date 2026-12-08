#include "bigint/demo_accessors.hpp"
#include <exception>
#include <iostream>
#include <regex>
#include <map>

//ToDo: cleanup main.cpp code
int main()
{
    std::map<std::string, int> customVars;
    Calculator calc;
    std::string equation;
    std::size_t precision;
    bool pad;
    int ans = 0;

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

        std::string varName;
        if (showVar(equation,varName)) {
            try
            {
                std::cout <<  varName << "=" << calc.getVariable(varName) << std::endl;
            }
            catch (const std::exception& error)
            {
                std::cerr << "ERROR:" << error.what() << std::endl;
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
                int value = calc.getVariable(varName);
                std::cout << varName << "=" << value << std::endl;
                //std::cout << varName << "=" << calc.toStringDec() << std::endl;

            }
            catch (const std::exception& error)
            {
                std::cerr << "ERROR:" << error.what() << std::endl;
            }
        }
        if (showScientific(equation, varName, precision, pad)) {
            try {
                int value = calc.getVariable(varName);
                std::cout << varName << "=" << calc.getVariable(varName) << std::endl;
                //std::cout << varName << "=" << calc.toStringSci(precision, pad) << std::endl;
            }
            catch (const std::exception& error)
            {
                std::cerr << "ERROR:" << error.what() << std::endl;
            }
        }

        std::smatch parts;
        if (!std::regex_match(equation, parts, format))
        {
            std::cout << "Please Enter a Valid Operation in Format: [number] [arithmetic] [number]" << std::endl;
            continue;
        }

        std::string num1 = parts[1].str();
        char op = parts[2].str()[0];
        std::string num2 = parts[3].str();

        std::cout << "parsed input:" << std::endl;
        std::cout << "num1: " << num1 << std::endl;
        std::cout << "operation: " << op << std::endl;
        std::cout << "num2: " << num2 << std::endl;

        try
        {
            ans = calc.operationHandle(num1, op, num2);
            std::cout << "result: " << ans << std::endl;
        }
        catch (const std::exception& error)
        {
            std::cerr << "ERROR:" << error.what() << std::endl;
            continue;
        }

        std::cout << "ans = " << ans << std::endl;
    }
    return 0;
}
