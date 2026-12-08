// (C) A.Voß, a.voss@fh-aachen.de, info@codebasedlearning.dev

#include "aoc/aoc.hpp"

//---

const array puzzles{
    Puzzle{.data = data_dir / "input.txt",
           .part1 = "sgpnwrsgjdgpdrsg", .part2 = "wrrdpgjdnwgsgjdn"},   // sample 0
    Puzzle{.data = R"(
Seed: abcde
Password start: 60
Password length: 8
)"sv, .part1 = "dceacbed", .part2 = "edebcaac"},                        // sample 1
};

//---

struct Params {
    string seed;
    Number start;                           // counts from 1
    Number length;
};

// note: trusted input
static Params paramsOf(const Lines& lines) {
    return {.seed = lines.at(0).substr(lines.at(0).find(':') + 2),
            .start = numbersIn(lines.at(1)).at(0),
            .length = numbersIn(lines.at(2)).at(0)};
}

/*
    seed='abcde', the triangle forms on top of the seed, so we need take these initial chars into account
    Step 1: abcde
            abcde a                 -> a
    Step 2: abcde a
            abcde acb               -> a cb
    Step 3: abcde acb
            abcde acbedc            -> a cb edc
    Step 4: abcde acbedc
            abcde acbedccaed        -> a cb edc caed
    Step 5: abcde acbedccaed
            abcde acbedccaedebcae   -> a cb edc caed ebcae

      a          1  T_1
      cb         3  T_2
     edc         6  T_3
     caed       10  T_4
    ebcae       15  T_5

    https://en.wikipedia.org/wiki/Triangular_number

    T_n = n*(n+1)/2

    assume we need the char at pos i=14 ('e')
    => what Triangle number n we are in, i.e. n with T_n=i ?
        => n = (sqrt(8i+1)-1)/2     (as integer)
        => n = (sqrt(113)-1)/2 = 9/2 = 4 (correct, as we do not have T_5)
    => T_n is the start position of this step
        => T_4 = 10
    => in step j (starting at 1), the k-th new char (k = 0 .. j-1) is copied from res[j-1 + j-1 - k]
       here: step j = n+1, and k=i-T_4=4
             step 5 = 4+1, and k=14-10=4
    => char at 2n-k = 8-4 = 4 ('e') => recursion

        if (i<ssize(seed)) return seed[i];
        i -= ssize(seed);
        const Number n = (isqrt(8*i+1) - 1)/2;
        const Number Tn = n*(n+1)/2;
        const Number k = i-Tn;
        return peek1(2*n-k,seed);           => it turns into a loop
*/

static char peek(Number i, const string& seed) {
    while (i >= ssize(seed)) {
        i -= ssize(seed);
        const Number n{(isqrt(8 * i + 1) - 1) / 2};
        i = 2 * n - (i - n * (n + 1) / 2);
    }
    return seed[i];
}

static string collectPw(const Params& params, const Number offset = 0) {
    const Number first{params.start - 1 + offset};
    return iota(first, first + params.length)
         | transform([&params](const Number i) { return peek(i, params.seed); })
         | to<string>();
}

// manually adding to res=seed per step works
//      for (int i=0; i<step; i++)
//          res += res.substr(step-1+step-1-i,1);
// but only for part 1... as always
static string part1(const Params& params) {
    return collectPw(params);
}

// adding a small offset...
static string part2(const Params& params) {
    return collectPw(params, 100'000'000'000'000LL);
}

/*
Input   | 0.045541000ms
Prepare | 0.001000000ms
Part 1: sgpnwrsgjdgpdrsg | ok | 0.000458000ms
Part 2: wrrdpgjdnwgsgjdn | ok | 0.000709000ms
*/
int main() {
    constexpr auto day{8};
    constexpr auto sample{0};

    puzzles[sample]
        .intro(day, sample)
        .prepare(paramsOf)
        .solve(part1, part2);

    return 0;
}
