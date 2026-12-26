# Derivatives Pricing Lab

A C++17 exercise comparing European option prices calculated with Black–Scholes–Merton against a Monte Carlo simulation. It also reports Greeks and the effect of changing spot price, volatility, interest rate or time to maturity.

## Run it

A C++17 compiler and GNU Make are enough. No third-party libraries or market feeds.

```sh
make test
./build/derivatives-lab --pairs 100000 --seed 42 --out reports/scenarios.csv
```

CMake configuration is included as an alternative; the GNU Make route and GitHub Actions workflow were verified.

## Sample result

Using S = K = 100, r = 5%, dividend yield = 2%, volatility = 20%, maturity = 1 year and 100,000 antithetic pairs:

| | Analytical price | Monte Carlo | 95% MC interval |
| --- | ---: | ---: | ---: |
| Call | 9.227006 | 9.240241 | [9.195063, 9.285420] |
| Put | 6.330081 | 6.338739 | [6.309668, 6.367810] |

Both analytical values fall within the intervals in these seeded runs. A +10% spot change increases the base call value by 6.734290, whereas a −10% move decreases it by 4.867148. The difference is an example of convexity.

See the [eight generated scenarios](reports/scenarios.csv) for the prices and Greeks.

## Implementation

[src/pricing.cpp](src/pricing.cpp) prices vanilla calls and puts under risk-neutral geometric Brownian motion with constant rate, dividend yield and volatility. It calculates delta, gamma, vega, theta and rho. Monte Carlo uses antithetic normal draws and Welford's streaming variance; each confidence interval is based on the standard error of the pair averages, not the individual paths.

The [43 numerical checks](tests/test_pricing.cpp) cover reference prices, put–call parity, finite-difference Greeks, spot/volatility monotonicity, invalid inputs and seeded simulation. The Make integration test also checks that the CLI generates eight scenarios and rejects too few pairs. Local tests and the initial hosted CI run passed.

The CSV reports vega and rho per percentage point, theta per calendar day, and the price change from the base scenario. C++ functions return raw units. Exact seeded Monte Carlo streams may vary across standard-library implementations.

## Limits and next experiments

Synthetic examples only: this demonstrates pricing and numerical validation, not an investment or trading strategy. There is no live market data, American exercise, volatility calibration, transaction cost or portfolio-level risk model. The approximate confidence intervals are not guaranteed for every run.

A useful next experiment is a convergence study using several independent seeds and increasing path counts, followed by a binomial-tree comparison.
