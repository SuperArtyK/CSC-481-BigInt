#include <gtest/gtest.h>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>

#include "bigint/bigint.hpp"
#include "test_arithmetic_helpers.hpp"

namespace {

using bigint_test::expectArithmeticCase;
using bigint_test::expectArithmeticValue;
using bigint_test::expectRepresentation;
using bigint_test::expectSelfArithmetic;
using bigint_test::Inspector;

template <typename T>
concept LeftShiftCount = requires(const BigInt& a, BigInt& b, T count) {
    { a << count } -> std::same_as<BigInt>;
    { b <<= count } -> std::same_as<BigInt&>;
};

template <typename T>
concept RightShiftCount = requires(const BigInt& a, BigInt& b, T count) {
    { a >> count } -> std::same_as<BigInt>;
    { b >>= count } -> std::same_as<BigInt&>;
};

template <typename... T>
constexpr bool acceptsCounts = ((LeftShiftCount<T> && RightShiftCount<T>) && ...);

template <typename T>
concept AnyShift = requires(const BigInt& a, T count) { a << count; }
    || requires(BigInt& a, T count) { a <<= count; }
    || requires(const BigInt& a, T count) { a >> count; }
    || requires(BigInt& a, T count) { a >>= count; };

static_assert(acceptsCounts<BigInt, bool, char, signed char, unsigned char,
                            short, unsigned short, int, unsigned int, long,
                            unsigned long, long long, unsigned long long,
                            wchar_t, char8_t, char16_t, char32_t>);
static_assert(!AnyShift<float> && !AnyShift<double> && !AnyShift<long double>);
static_assert(!AnyShift<std::string_view> && !AnyShift<const char*>);

constexpr auto left = [](const BigInt& a, const BigInt& n) { return a << n; };
constexpr auto leftAssign = [](BigInt& a, const BigInt& n) -> BigInt& { return a <<= n; };
constexpr auto right = [](const BigInt& a, const BigInt& n) { return a >> n; };
constexpr auto rightAssign = [](BigInt& a, const BigInt& n) -> BigInt& { return a >>= n; };

void expectShifts(std::string_view input, std::string_view count,
                  std::string_view expectedLeft, std::string_view expectedRight) {
    expectArithmeticCase(input, count, expectedLeft, left, leftAssign);
    expectArithmeticCase(input, count, expectedRight, right, rightAssign);
}

template <typename Count>
void expectNativeShifts(Count count, std::string_view expectedLeft,
                        std::string_view expectedRight) {
    const BigInt value = -9;
    expectArithmeticValue(value << count, expectedLeft);
    expectArithmeticValue(value >> count, expectedRight);
    BigInt updated = value;
    EXPECT_EQ(&(updated <<= count), &updated);
    expectArithmeticValue(updated, expectedLeft);
    updated = value;
    EXPECT_EQ(&(updated >>= count), &updated);
    expectArithmeticValue(updated, expectedRight);
    expectArithmeticValue(value, "-9");
}

template <typename Count>
void expectRejectedCount(std::string_view input, const Count& count) {
    BigInt value(input);
    const auto limbs = Inspector::getLimbs(value);
    const bool negative = Inspector::getNegative(value);
    EXPECT_THROW((void)(value << count), std::domain_error);
    expectRepresentation(value, limbs, negative);
    EXPECT_THROW((void)(value >> count), std::domain_error);
    expectRepresentation(value, limbs, negative);
    EXPECT_THROW(value <<= count, std::domain_error);
    expectRepresentation(value, limbs, negative);
    EXPECT_THROW(value >>= count, std::domain_error);
    expectRepresentation(value, limbs, negative);
}

} // namespace

TEST(BigintBitshifts, ZeroSignAndFloorRounding) {
    expectShifts("0", "0", "0", "0");
    expectShifts("0", "19", "0", "0");
    expectShifts("-9", "0", "-9", "-9");
    expectShifts("9", "1", "18", "4");
    expectShifts("-9", "1", "-18", "-5");
    expectShifts("-8", "1", "-16", "-4");
    expectShifts("-3", "1", "-6", "-2");
    expectShifts("-1", "1", "-2", "-1");
    expectShifts("1", "1", "2", "0");
    expectShifts("-524289", "19", "-274878431232", "-2");
    expectShifts("-524288", "19", "-274877906944", "-1");
    expectShifts("-786432", "19", "-412316860416", "-2");
}

TEST(BigintBitshifts, NativeCountTypes) {
    expectNativeShifts(false, "-9", "-9");
    expectNativeShifts(true, "-18", "-5");
    expectNativeShifts(static_cast<signed char>(2), "-36", "-3");
    expectNativeShifts(static_cast<unsigned short>(2), "-36", "-3");
    expectNativeShifts(2, "-36", "-3");
    expectNativeShifts(2UL, "-36", "-3");
    expectNativeShifts(2LL, "-36", "-3");
    expectNativeShifts(2ULL, "-36", "-3");
}

TEST(BigintBitshifts, IndependentMultiLimbOracle) {
    struct Case { std::string_view input, count, left, right; };
    // Generated offline using Python arbitrary-precision integer shifts.
    const Case cases[]{
        {"1", "17",
         "131072",
         "0"},
        {"1", "18",
         "262144",
         "0"},
        {"1", "19",
         "524288",
         "0"},
        {"1", "35",
         "34359738368",
         "0"},
        {"1", "36",
         "68719476736",
         "0"},
        {"1", "37",
         "137438953472",
         "0"},
        {"1", "59",
         "576460752303423488",
         "0"},
        {"1", "60",
         "1152921504606846976",
         "0"},
        {"1", "61",
         "2305843009213693952",
         "0"},
        {"1", "63",
         "9223372036854775808",
         "0"},
        {"1", "64",
         "18446744073709551616",
         "0"},
        {"1", "65",
         "36893488147419103232",
         "0"},
        {"1", "127",
         "170141183460469231731687303715884105728",
         "0"},
        {"1", "128",
         "340282366920938463463374607431768211456",
         "0"},
        {"999999999999999999", "18",
         "262143999999999999737856",
         "3814697265624"},
        {"1000000000000000000", "19",
         "524288000000000000000000",
         "1907348632812"},
        {"1000000000000000001", "60",
         "1152921504606846977152921504606846976",
         "0"},
        {"-1000000000000000001", "60",
         "-1152921504606846977152921504606846976",
         "-1"},
        {"-1000000000000000000", "59",
         "-576460752303423488000000000000000000",
         "-2"},
        {"999999999999999999999999999999999999", "36",
         "68719476735999999999999999999999999931280523264",
         "14551915228366851806640624"},
        {"-999999999999999999999999999999999999", "61",
         "-2305843009213693951999999999999999997694156990786306048",
         "-433680868994201774"},
        {"1000000000000000000000000000000000000000000000000000001", "128",
         "340282366920938463463374607431768211456000000000000000340282366920938463463374607431768211456",
         "2938735877055718"},
        {"-1000000000000000000000000000000000000000000000000000001", "180",
         "-1532495540865888858358347027150309183618739122183602177532495540865888858358347027150309183618739122183602176",
         "-1"},
        {"123456789012345678901234567890", "256",
         "14295319530270048417717573564497208243613475764795879672217150844329728065263298309365869528313272247255040",
         "0"},
        {"-123456789012345678901234567890", "513",
         "-3310569829449956967413240484906462526514901688600395852549101187179243137519150027016671552717323935390005275490621155832385812553217599944584146748083392261127336797382432479122554880",
         "-1"},
        {"1", "1024",
         "179769313486231590772930519078902473361797697894230657273430081157732675805500963132708477322407536021120113879871393357658789768814416622492847430639474124377767893424865485276302219601246094119453082952085005768838150682342462881473913110540827237163350510684586298239947245938479716304835356329624224137216",
         "0"},
        {"-953806461071313435890661118454347228558115072348858472496901617185412178126827171624954499", "17",
         "-125017320465539194669060734118048199941569258762909577707113888767726345011439491039226036092928",
         "-7276965797968394744038857410082605198349876955786578922248089730723664689077966092110"},
        {"879507023883646599100306983635554959035839974051650543010149556758775320530299822310982480", "18",
         "230557489268954654074550873918158919181491234157795879946852645406972397625094916619890191237120",
         "3355053039106928249741771635572643123763427635389902278938863970790005952950667657131"},
        {"-523465555864347912482964441792771381289796914836068754056561174442219353322083447796592512", "19",
         "-274446709353007238339868461258648521953665044885572814926806345025962300314528486678379894931456",
         "-998431312302299332586220630250494730548471288368356235612032269367636400837103744119"},
        {"12304093879163657931672138438654554934849095074675551485569986327386709777799321171803736", "36",
         "845530893086746986372205395014493050985796384654818743060596915124689082251064180542359095209885696",
         "179048131091457004828729818671920728736573001874429631942912038755991813054414"},
        {"-3965447992046983011849315086910101542801546614276742297832713766722188291085969121002069", "59",
         "-2285925132715503907571372931017207005841025900580051366617293893450962088969477354415695747850629831196672",
         "-6878955724568992464734223738817046790025485175420938244576624387986352"},
        {"129260475037922401300732671611082283689798564648904450208314534325997331857827365811871159", "60",
         "149027181366917280336018962607795177930983562556384531692791273542046715358093119786171676561482933740765184",
         "112115590282099026904424787449874350167727952856063346726284957124636826"},
        {"134344139991319734540085890719883757244413493786875430216700045094915347748702769312114588", "64",
         "2478211968222483686206233929163550362736448352159191969027920083574417160704486761625230075154923038292574208",
         "7282810421964279649176411826968307132945532196624279637264594999157733"},
        {"-249398442883252971406297840634599709973407895433130699806269440523637549052992847787817789", "127",
         "-42432946225354900832863281002026512388750621886261673183021556807659262786289568030527933771454587194511691409395027970875195392",
         "-1465832303565694007992840139692709069304466093022485"},
        {"-762235565273000847684913711135073642631364324072822892112695617266168941913715829673681489", "255",
         "-44130424296973733909665269496385007196170400125862963435039537456919743574610693296447195126957924394442789683006977959505020583893413049899302091754049352713059172352",
         "-13165589640771"},
        {"12469094725097964995084278395013384384351809444490819411427146276654324558085140023586882", "512",
         "167183227134373902885046550260276724053727092912492554088977610302059073958281965701814898252689128994481466800950414514356074675333917722875203451082170241756701757616918461757024664129480182917122026285144881903910907933684367869362854428672",
         "0"},
    };
    for (const auto& c : cases) {
        expectShifts(c.input, c.count, c.left, c.right);
    }
}

TEST(BigintBitshifts, DeterministicNativeIntegerOracle) {
    std::mt19937_64 generator(48145);
    for (int i = 0; i < 128; ++i) {
        const auto value = static_cast<std::int64_t>(generator() % 2000000001ULL) - 1000000000;
        const unsigned int bits = static_cast<unsigned int>(generator() % 32);
        const std::int64_t factor = std::int64_t{1} << bits;
        // Multiplication fits in int64_t. Correct truncating division to floor.
        const auto floor = value / factor - (value % factor < 0 ? 1 : 0);
        expectShifts(std::to_string(value), std::to_string(bits),
                     std::to_string(value * factor), std::to_string(floor));
    }
}

TEST(BigintBitshifts, VeryLargeMagnitudes) {
    constexpr std::size_t digits = 100 * LIMB_DIGITS;
    const std::string power = "1" + std::string(digits, '0');
    const std::string plusOne = "1" + std::string(digits - 1, '0') + "1";
    // 10^18 / 2^18 = 5^18 = 3814697265625.
    const std::string quotient = "3814697265625" + std::string(digits - 18, '0');
    const std::string rounded = "3814697265625" + std::string(digits - 19, '0') + "1";
    expectShifts(power, "18", "262144" + std::string(digits, '0'), quotient);
    expectShifts("-" + power, "18", "-262144" + std::string(digits, '0'), "-" + quotient);
    expectShifts("-" + plusOne, "18", "-262144" + std::string(digits - 6, '0') + "262144",
                 "-" + rounded);
}

TEST(BigintBitshifts, HugeCountsAndCapacityRejection) {
    // This count exceeds 60 * SIZE_MAX on any supported platform, so it
    // provably exceeds the left-shift capacity of every nonzero value.
    const std::string hugeText = "1" + std::string(std::numeric_limits<std::size_t>::digits10 + 4, '0');
    const BigInt huge(hugeText);
    expectShifts("0", hugeText, "0", "0");
    expectArithmeticCase("123456789012345678901234567890", hugeText, "0", right, rightAssign);
    expectArithmeticCase("-123456789012345678901234567890", hugeText, "-1", right, rightAssign);
    const auto nativeHuge = std::numeric_limits<unsigned long long>::max();
    const BigInt zero = 0, positive = 42, negative = -42;
    expectArithmeticValue(zero << nativeHuge, "0");
    BigInt updated = zero;
    expectArithmeticValue(updated <<= nativeHuge, "0");
    expectArithmeticValue(positive >> nativeHuge, "0");
    expectArithmeticValue(negative >> nativeHuge, "-1");
    updated = positive;
    expectArithmeticValue(updated >>= nativeHuge, "0");
    updated = negative;
    expectArithmeticValue(updated >>= nativeHuge, "-1");
    for (const std::string_view input : {"1", "-1", "123456789012345678901"}) {
        BigInt value(input);
        const auto limbs = Inspector::getLimbs(value);
        const bool sign = Inspector::getNegative(value);
        EXPECT_THROW((void)(value << huge), std::length_error);
        expectRepresentation(value, limbs, sign);
        EXPECT_THROW(value <<= huge, std::length_error);
        expectRepresentation(value, limbs, sign);
        expectArithmeticValue(huge, hugeText);
    }
}

TEST(BigintBitshifts, NegativeCountsPreserveRepresentation) {
    const BigInt hugeNegative("-10000000000000000000000000000000000000000");
    for (const std::string_view input : {"0", "1", "-1", "123456789012345678901", "-123456789012345678901"}) {
        expectRejectedCount(input, -1);
        expectRejectedCount(input, std::numeric_limits<long long>::min());
        expectRejectedCount(input, hugeNegative);
    }
    expectArithmeticValue(hugeNegative, "-10000000000000000000000000000000000000000");
    BigInt self = -5;
    EXPECT_THROW(self <<= self, std::domain_error);
    expectArithmeticValue(self, "-5");
    EXPECT_THROW(self >>= self, std::domain_error);
    expectArithmeticValue(self, "-5");
}

TEST(BigintBitshifts, SelfAliasing) {
    expectSelfArithmetic("0", "0", left, leftAssign);
    expectSelfArithmetic("5", "160", left, leftAssign);
    expectSelfArithmetic("19", "9961472", left, leftAssign);
    expectSelfArithmetic("0", "0", right, rightAssign);
    expectSelfArithmetic("5", "0", right, rightAssign);
    expectSelfArithmetic("10000000000000000000000000000000000000000", "0", right, rightAssign);
}

TEST(BigintBitshifts, CrossOperatorConsistency) {
    const BigInt original("-1234567890123456789012345678901234567890");
    for (const unsigned int bits : {0U, 1U, 18U, 19U, 64U, 127U}) {
        const BigInt shifted = original << bits;
        expectArithmeticValue(shifted >> bits, "-1234567890123456789012345678901234567890");
        // Compare representations against the already independently tested shifts.
        const BigInt combined = original >> (bits + 19);
        const BigInt staged = (original >> bits) >> 19;
        expectRepresentation(staged, Inspector::getLimbs(combined), Inspector::getNegative(combined));
        EXPECT_TRUE(staged.isNormalised());
    }
}
