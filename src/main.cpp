#include "pricing.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace derivatives;

namespace {
struct Scenario { std::string label; Option option; };

std::size_t parse_pairs(const std::string& value) {
    if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
        throw std::invalid_argument("pairs must be an unsigned integer");
    const auto n = std::stoull(value);
    if (n < 2 || n > 10'000'000) throw std::invalid_argument("pairs must be 2..10000000");
    return static_cast<std::size_t>(n);
}

void run(std::ostream& out, std::size_t pairs, std::uint64_t seed) {
    const Option call{OptionType::Call, 100, 100, .05, .02, .20, 1};
    auto put = call; put.type = OptionType::Put;
    auto spot_up = call; spot_up.spot *= 1.10;
    auto spot_down = call; spot_down.spot *= .90;
    auto vol_up = call; vol_up.volatility += .05;
    auto vol_down = call; vol_down.volatility -= .05;
    auto shorter = call; shorter.maturity = .5;
    auto rate_up = call; rate_up.rate += .01;
    const std::vector<Scenario> cases{
        {"base_call", call}, {"base_put", put}, {"spot_up_10pct", spot_up},
        {"spot_down_10pct", spot_down}, {"vol_up_5pt", vol_up},
        {"vol_down_5pt", vol_down}, {"half_maturity", shorter}, {"rate_up_1pt", rate_up}
    };
    const double base_call = black_scholes(call).price;
    const double base_put = black_scholes(put).price;
    out << "scenario,type,spot,strike,rate,dividend,volatility,maturity,analytic,"
        << "monte_carlo,mc_standard_error,ci95_low,ci95_high,mc_minus_analytic,"
        << "delta,gamma,vega_per_point,theta_per_day,rho_per_point,scenario_price_change,"
        << "antithetic_pairs,seed\n";
    out << std::fixed << std::setprecision(8);
    for (const auto& scenario : cases) {
        const Option& o = scenario.option;
        const auto analytic = black_scholes(o);
        const auto mc = monte_carlo(o, pairs, seed);
        const bool is_call = o.type == OptionType::Call;
        // Common random numbers across scenarios improve the comparison of price changes.
        out << scenario.label << ',' << (is_call ? "call" : "put") << ','
            << o.spot << ',' << o.strike << ',' << o.rate << ',' << o.dividend << ','
            << o.volatility << ',' << o.maturity << ','
            << analytic.price << ',' << mc.price << ',' << mc.standard_error << ','
            << mc.ci_low << ',' << mc.ci_high << ',' << mc.price-analytic.price << ','
            << analytic.delta << ',' << analytic.gamma << ',' << analytic.vega*0.01 << ','
            << analytic.theta/365.0 << ',' << analytic.rho*0.01 << ','
            << analytic.price-(is_call ? base_call : base_put) << ',' << pairs << ',' << seed << '\n';
    }
}
} // namespace

int main(int argc, char** argv) {
    try {
        std::size_t pairs = 100000;
        std::uint64_t seed = 42;
        std::string path;
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--help") {
                std::cout << "Usage: derivatives-lab [--pairs N] [--seed N] [--out CSV]\n";
                return 0;
            }
            if (i+1 >= argc) throw std::invalid_argument("missing argument value: " + arg);
            const std::string value = argv[++i];
            if (arg == "--pairs") pairs = parse_pairs(value);
            else if (arg == "--seed") {
                if (value.empty() || value.find_first_not_of("0123456789") != std::string::npos)
                    throw std::invalid_argument("seed must be an unsigned integer");
                seed = std::stoull(value);
            } else if (arg == "--out") path = value;
            else throw std::invalid_argument("unknown argument: " + arg);
        }
        if (path.empty()) run(std::cout, pairs, seed);
        else {
            std::ofstream file(path);
            if (!file) throw std::runtime_error("could not open output file: " + path);
            run(file, pairs, seed);
            // Closing flushes buffered data and exposes late I/O failures.
            file.close();
            if (!file) throw std::runtime_error("write failed: " + path);
            std::cout << "Wrote eight synthetic scenarios to " << path << '\n';
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "derivatives-lab: " << e.what() << '\n';
        return 2;
    }
}
