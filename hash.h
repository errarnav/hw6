#ifndef HASH_H
#define HASH_H

#include <string>
#include <cstddef>
#include <ctime>
#include <cstdlib>

typedef std::size_t HASH_INDEX_T;

struct MyStringHash {
    HASH_INDEX_T rValues[5];

    /**
     * @brief Construct a new MyStringHash object
     * @param debug If true, uses fixed r-values (given). If false, uses random r-values.
     */
    MyStringHash(bool debug = true)
    {
        if(debug) {
            rValues[0] = 983132572u;
            rValues[1] = 1468777056u;
            rValues[2] = 552714139u;
            rValues[3] = 984953261u;
            rValues[4] = 261934300u;
        } else {
            generateRValues();
        }
    }

    /**
     * @brief Hash function h(k)
     */
    HASH_INDEX_T operator()(const std::string& k) const
    {
        // w[0..4], zero-padded leading groups
        unsigned long long w[5] = {0ULL, 0ULL, 0ULL, 0ULL, 0ULL};

        // Fill from the end: w[4] is last 6 chars, w[3] previous 6, etc.
        int i = static_cast<int>(k.size()) - 1;
        for(int wi = 4; wi >= 0 && i >= 0; --wi)
        {
            unsigned long long value = 0ULL;
            unsigned long long power = 1ULL; // 36^0

            // Up to 6 chars per group
            for(int j = 0; j < 6; ++j)
            {
                if(i < 0) break;
                value += static_cast<unsigned long long>(letterDigitToNumber(k[i])) * power;
                power *= 36ULL;
                --i;
            }
            w[wi] = value;
        }

        // h(k) = sum_{i=0..4} r[i] * w[i]
        unsigned long long hash = 0ULL;
        for(int t = 0; t < 5; ++t) {
            hash += static_cast<unsigned long long>(rValues[t]) * w[t];
        }
        return static_cast<HASH_INDEX_T>(hash);
    }

private:
    /**
     * @brief Map a-z => 0-25, 0-9 => 26-35. Uppercase treated as lowercase.
     */
    HASH_INDEX_T letterDigitToNumber(char ch) const
    {
        if(ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');

        if(ch >= 'a' && ch <= 'z') return static_cast<HASH_INDEX_T>(ch - 'a');
        if(ch >= '0' && ch <= '9') return static_cast<HASH_INDEX_T>(26 + (ch - '0'));

        // Inputs promised to be only letters/digits; return 0 for safety.
        return 0;
    }

    /**
     * @brief Generate random r-values using srand(time(0)) + rand()
     */
    void generateRValues()
    {
        std::srand(static_cast<unsigned int>(std::time(0)));
        for(int i = 0; i < 5; ++i) {
            rValues[i] = static_cast<HASH_INDEX_T>(std::rand());
        }
    }
};

#endif