#ifndef DERIVATIVES_PRICING_HPP
#define DERIVATIVES_PRICING_HPP

#include <cstddef>
#include <cstdint>

namespace derivatives {

enum class OptionType { Call, Put };

// All rates are continuously compounded annual decimal rates. Time is in years.
struct Option {
    OptionType type;
    double spot;
    double strike;
    double rate;
    double dividend;
    double volatility;
    double maturity;
};

struct Greeks {
    double price;
    double delta;
    double gamma;
    double vega;  // derivative with respect to volatility, in decimal units
    double theta; // derivative with respect to passage of one calendar year
    double rho;   // derivative with respect to interest rate, in decimal units
};

struct Simulation {
    double price;
    double standard_error;
    double ci_low;
    double ci_high;
    std::size_t path_pairs;
};

void validate(const Option& option);
Greeks black_scholes(const Option& option);
Simulation monte_carlo(const Option& option, std::size_t path_pairs, std::uint64_t seed);

} // namespace derivatives

#endif
