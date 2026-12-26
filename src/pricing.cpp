#include "pricing.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>

namespace derivatives {
namespace {
constexpr double pi = 3.14159265358979323846;
double cdf(double x) { return 0.5 * std::erfc(-x / std::sqrt(2.0)); }
double pdf(double x) { return std::exp(-0.5 * x * x) / std::sqrt(2.0 * pi); }

double discounted_payoff(const Option& o, double z, double discount) {
    const double terminal = o.spot * std::exp(
        (o.rate - o.dividend - 0.5 * o.volatility * o.volatility) * o.maturity
        + o.volatility * std::sqrt(o.maturity) * z);
    const double intrinsic = o.type == OptionType::Call
        ? terminal - o.strike : o.strike - terminal;
    const double result = discount * std::max(0.0, intrinsic);
    if (!std::isfinite(result)) throw std::overflow_error("simulated payoff overflow");
    return result;
}

void ensure_finite(std::initializer_list<double> values) {
    for (double value : values)
        if (!std::isfinite(value)) throw std::overflow_error("non-finite pricing output");
}
} // namespace

void validate(const Option& o) {
    if (!std::isfinite(o.spot) || !std::isfinite(o.strike) ||
        !std::isfinite(o.rate) || !std::isfinite(o.dividend) ||
        !std::isfinite(o.volatility) || !std::isfinite(o.maturity))
        throw std::invalid_argument("all pricing inputs must be finite");
    if (o.spot <= 0.0 || o.strike <= 0.0 || o.volatility <= 0.0 || o.maturity <= 0.0)
        throw std::invalid_argument("spot, strike, volatility, and maturity must be positive");
    if (o.type != OptionType::Call && o.type != OptionType::Put)
        throw std::invalid_argument("invalid option type");
}

Greeks black_scholes(const Option& o) {
    validate(o);
    const double root_t = std::sqrt(o.maturity);
    const double s_disc = std::exp(-o.dividend * o.maturity);
    const double k_disc = std::exp(-o.rate * o.maturity);
    const double d1 = (std::log(o.spot) - std::log(o.strike)
        + (o.rate - o.dividend + 0.5 * o.volatility * o.volatility) * o.maturity)
        / (o.volatility * root_t);
    const double d2 = d1 - o.volatility * root_t;
    const double density = pdf(d1);
    const double common_theta = -o.spot * s_disc * density * o.volatility / (2.0 * root_t);

    Greeks g{};
    g.gamma = s_disc * density / (o.spot * o.volatility * root_t);
    g.vega = o.spot * s_disc * density * root_t;
    if (o.type == OptionType::Call) {
        g.price = o.spot * s_disc * cdf(d1) - o.strike * k_disc * cdf(d2);
        g.delta = s_disc * cdf(d1);
        g.theta = common_theta - o.rate * o.strike * k_disc * cdf(d2)
            + o.dividend * o.spot * s_disc * cdf(d1);
        g.rho = o.strike * o.maturity * k_disc * cdf(d2);
    } else {
        g.price = o.strike * k_disc * cdf(-d2) - o.spot * s_disc * cdf(-d1);
        g.delta = -s_disc * cdf(-d1);
        g.theta = common_theta + o.rate * o.strike * k_disc * cdf(-d2)
            - o.dividend * o.spot * s_disc * cdf(-d1);
        g.rho = -o.strike * o.maturity * k_disc * cdf(-d2);
    }
    ensure_finite({g.price, g.delta, g.gamma, g.vega, g.theta, g.rho});
    return g;
}

Simulation monte_carlo(const Option& o, std::size_t pairs, std::uint64_t seed) {
    validate(o);
    if (pairs < 2) throw std::invalid_argument("at least two antithetic pairs required");
    const double discount = std::exp(-o.rate * o.maturity);
    std::mt19937_64 rng(seed);
    std::normal_distribution<double> normal(0.0, 1.0);
    double mean = 0.0, m2 = 0.0;
    // Treat each antithetic pair's average payoff as one independent observation.
    for (std::size_t i = 0; i < pairs; ++i) {
        const double z = normal(rng);
        const double payoff = 0.5 * discounted_payoff(o, z, discount)
                            + 0.5 * discounted_payoff(o, -z, discount);
        const double delta = payoff - mean;
        mean += delta / static_cast<double>(i + 1);
        m2 += delta * (payoff - mean);
    }
    const double se = std::sqrt(std::max(0.0, m2 / static_cast<double>(pairs - 1))
                               / static_cast<double>(pairs));
    ensure_finite({mean, se});
    return {mean, se, mean - 1.95996398454 * se, mean + 1.95996398454 * se, pairs};
}

} // namespace derivatives
