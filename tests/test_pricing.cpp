#include "pricing.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

using namespace derivatives;

namespace {
int checks = 0;
void expect(bool ok, const std::string& name) {
    if (!ok) throw std::runtime_error(name);
    ++checks;
}
void near(double actual, double expected, double tol, const std::string& name) {
    expect(std::abs(actual - expected) <= tol, name + ": expected " + std::to_string(expected)
           + ", got " + std::to_string(actual));
}
template<class F> void rejects(F fun, const std::string& name) {
    bool thrown = false;
    try { fun(); } catch (const std::invalid_argument&) { thrown = true; }
    expect(thrown, name);
}
double price(Option o) { return black_scholes(o).price; }
void check_greeks(Option o) {
    const auto g = black_scholes(o);
    const double h = .001;
    auto up = o, down = o;
    up.spot += h; down.spot -= h;
    near(g.delta, (price(up)-price(down))/(2*h), 1e-7, "delta finite difference");
    near(g.gamma, (price(up)-2*price(o)+price(down))/(h*h), 1e-5, "gamma finite difference");
    up = o; down = o; up.volatility += h; down.volatility -= h;
    near(g.vega, (price(up)-price(down))/(2*h), .001, "vega finite difference");
    up = o; down = o; up.rate += h; down.rate -= h;
    near(g.rho, (price(up)-price(down))/(2*h), .001, "rho finite difference");
    up = o; down = o; up.maturity += h; down.maturity -= h;
    near(g.theta, -(price(up)-price(down))/(2*h), .001, "theta finite difference");
}
} // namespace

int main() {
    try {
        Option call{OptionType::Call,100,100,.05,0,.2,1};
        Option put=call; put.type=OptionType::Put;
        near(price(call), 10.450583572, 1e-8, "standard call price");
        near(price(put), 5.573526022, 1e-8, "standard put price");
        for (double dividend : {0., .03}) {
            call.dividend=put.dividend=dividend;
            near(price(call)-price(put),
                 call.spot*std::exp(-dividend*call.maturity)-call.strike*std::exp(-call.rate*call.maturity),
                 1e-10, "put-call parity");
            check_greeks(call);
            check_greeks(put);
            expect(black_scholes(call).delta > 0 && black_scholes(put).delta < 0, "delta signs");
            expect(black_scholes(call).gamma > 0, "positive gamma");
            expect(black_scholes(call).vega > 0, "positive vega");
        }
        auto bigger=call; bigger.spot*=1.1;
        expect(price(bigger) > price(call), "call increases with spot");
        auto more_vol=call; more_vol.volatility+=.05;
        expect(price(more_vol) > price(call), "call increases with vol");
        for (auto option : {call, put}) {
            const auto a = monte_carlo(option, 100000, 42);
            const auto b = monte_carlo(option, 100000, 42);
            near(a.price, b.price, 0, "same seed deterministic in same implementation");
            expect(a.standard_error > 0 && a.ci_low < a.price && a.ci_high > a.price, "valid interval");
            expect(std::abs(a.price-price(option)) <= 4*a.standard_error,
                   "seeded Monte Carlo agrees within four estimated standard errors");
        }
        auto invalid=call; invalid.spot=-1;
        rejects([&] { black_scholes(invalid); }, "negative spot rejected");
        invalid=call; invalid.volatility=0;
        rejects([&] { black_scholes(invalid); }, "zero vol rejected");
        invalid=call; invalid.rate=std::numeric_limits<double>::quiet_NaN();
        rejects([&] { black_scholes(invalid); }, "NaN rejected");
        invalid=call; invalid.maturity=0;
        rejects([&] { black_scholes(invalid); }, "expired option rejected");
        rejects([&] { monte_carlo(call, 1, 42); }, "one pair rejected");
        std::cout << checks << " pricing checks passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
