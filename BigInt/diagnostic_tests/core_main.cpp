#include "bigint/bigint.hpp"

bool checkDiagnosticPeer(bool expectedEnabled);

int main() {
    // Exercise out-of-line construction and an inline diagnostic statement.
    BigInt value{"42"};
    value.setNegative(true);
    cdbg << "Core diagnostic consumer: main" << NLC;

    if (value.toStringDec() != "-42") {
        return 1;
    }
    return checkDiagnosticPeer(DEBUGMODE != 0) ? 0 : 2;
}
