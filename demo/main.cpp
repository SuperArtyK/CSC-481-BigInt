#include "bigint/demo_accessors.hpp"
#include <exception>
#include <iostream>
#include <regex>

//ToDo: cleanup main.cpp code
int main(){
    Calculator calc;
    std::string equation;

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

        std::smatch parts;
        if (std::regex_match(equation, parts, format))
        {
            std::string num1 = parts[1].str();
            char op = parts[2].str()[0];
            std::string num2 = parts[3].str();

            try {
                int result = calc.operationHandle(num1, op, num2);

                std::cout << "result: " << result << std::endl;
            }
            catch (const std::exception& error) {
                std::cerr << "ERROR:" << error.what() << std::endl;
            }

            continue;
        }

        // NEW: Handle standalone literals, unary expressions,
        // and bare variable references
        try {
            int result = calc.evaluate(equation);

            std::cout << "result: " << result << std::endl;
        }
        catch (const std::exception& error) {
            std::cerr << "ERROR:" << error.what() << std::endl;
        }
    }

    return 0;
}
