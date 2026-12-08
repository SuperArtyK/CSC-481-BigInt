#include "bigint/bigint_config.hpp"
#include "bigint/utils.hpp"
#include "bigint/bigint.hpp"

bool checkDiagnosticPeer(bool expectedEnabled) {
    BigInt value{"73"};
    value.setNegative(true);
    cdbg << "Core diagnostic consumer: peer" << NLC;

    return (DEBUGMODE != 0) == expectedEnabled && value.toStringDec() == "-73";
}
