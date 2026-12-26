# Derivatives Pricing Lab (C++17)

An educational quantitative-finance prototype that compares analytical Black–Scholes–Merton prices for European vanilla calls and puts with an independently calculated Monte Carlo estimate, computes first- and second-order sensitivities, and exports a reproducible risk scenario table.

No live market data, real orders, trading recommendations, or brokerage connection. All inputs are synthetic examples.

## Run locally

Prerequisites: a standards-compatible C++17 compiler and GNU Make. No third-party libraries.

```sh
make test
./build/derivatives-lab --pairs 100000 --seed 42 --out reports/scenarios.csv
```

Optional CMake route:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The Make route was verified locally. CMake build instructions and hosted CI are included; neither was verified locally because CMake is not installed in the test environment.

## Pricing model

Assume risk-neutral geometric Brownian motion, a constant continuous risk-free interest rate r, constant continuous dividend yield q and constant volatility σ. European exercise is only at maturity T. The analytical formula uses:

```text
d1 = [ln(S/K) + (r - q + σ²/2) T] / (σ sqrt(T))
d2 = d1 - σ sqrt(T)
call = S exp(-qT) N(d1) - K exp(-rT) N(d2)
put  = K exp(-rT) N(-d2) - S exp(-qT) N(-d1)
```

The simulation discounts the expected terminal payoff under the same assumptions using independent standard normal draws and antithetic pairs Z and −Z. It computes mean and variance with Welford's streaming algorithm, so simulated paths need not be stored. Its reported 95% confidence interval uses the standard error of **pair averages**, not the incorrectly assumed independence of two paths in each pair. The random seed is fixed; exact streams may differ between standard-library implementations of the normal distribution.

Analytical price sensitivities include delta (∂price/∂S), gamma (∂²price/∂S²), vega (∂price/∂σ), theta (negative derivative with respect to time-to-maturity) and rho (∂price/∂r). The CSV scales vega and rho to a one-percentage-point change and theta to a single 365-day calendar day; the C++ API returns raw annual/decimal units.

## Reproduced synthetic results

For S=K=100, r=5%, q=2%, σ=20%, T=1 year, 100,000 antithetic pairs and seed 42:

| Instrument | Black–Scholes price | Monte Carlo price | MC 95% CI |
|---|---:|---:|---:|
| Call | 9.227006 | 9.240241 | [9.195063, 9.285420] |
| Put | 6.330081 | 6.338739 | [6.309668, 6.367810] |

The analytical price falls within the simulated 95% confidence interval in these two seeded examples. This is evidence for these synthetic runs, not a guarantee of interval coverage in every run.

For the base call, a +10% spot move changes the analytical price by +6.734290; a −10% spot move changes it by −4.867148. The asymmetric response demonstrates convexity. A +5-point volatility shift raises value by +1.896756. See [full scenario data](reports/scenarios.csv).

## Validation

- 43 C++ pricing checks pass locally with GCC and C++17.
- Standard no-dividend call/put reference values and put–call parity.
- Central finite differences agree with the analytical Greeks for calls and puts, with and without dividends.
- Positive gamma/vega, delta signs, spot/volatility monotonicity.
- Reproducible seeded simulation in the same compiled implementation; its estimate is tested against the analytical value within four estimated standard errors.
- Reject non-finite values, nonpositive spot/strike/maturity/volatility and insufficient number of simulated pairs.
- Command-line integration generates eight scenarios with the expected row count and rejects invalid arguments.

## Limitations / next experiments

The model does not cover American exercise, jumps, stochastic volatility, default risk, dynamic hedging, transaction costs, term structures, calibration, or market microstructure. Positive volatility and maturity are required. It prices one synthetic option at a time; the scenario output is not a portfolio risk metric such as VaR. Error bars are approximate normal intervals for the sample mean. Common random numbers across scenarios improve comparisons but the output does not compute a confidence interval for scenario differences.

Potential extensions: numerical stability across near-zero maturities, binomial trees, variance-reduced sensitivities, convergence charts with several independent seeds, and validation against licensed historical market data.

## Interview walkthrough

1. Derive the discounted terminal payoff and why risk-neutral drift is r−q.
2. Explain why the call/put parity check is independent of a pricing table.
3. Trace antithetic pairs and why standard error uses the number of pairs.
4. Demonstrate central finite differences for delta/vega and interpret gamma.
5. Run spot and volatility stresses; explain how nonlinear repricing differs from the first-order Greek approximation.
6. Distinguish a model-validation test from a live investment decision. This prototype is for learning only.

## Files

- `include/pricing.hpp` and `src/pricing.cpp`: validated pricing, Greeks, Monte Carlo.
- `src/main.cpp`: command-line scenario generator.
- `tests/test_pricing.cpp`: numerical checks.
- `reports/scenarios.csv`: seeded example output.
- `Makefile`, `CMakeLists.txt`, and GitHub Actions workflow: build/test entry points.
