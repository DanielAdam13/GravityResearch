#pragma once
#include "PhysicsHelpers.h"
#include "FailureSearch.h"

#include <vector>
#include <array>
#include <numbers>
#include <cstdint>

namespace gravity
{
    struct StepToleranceRow
    {
        int stepCount;
        std::array<double, 4> failureDistance;
        std::array<double, 4> failureChange{};
    };

    inline constexpr std::array<double, 4> PhaseChecks{ 0.0, std::numbers::pi / 2.0, std::numbers::pi, std::numbers::pi * 1.5 };

    // Decide on the step count per local orbit:
    // At what point the returned Failure Distance is < [tolerance] for step count of N and 2N?
    inline std::vector<StepToleranceRow> RunStepToleranceTest(double mu, double tPropagation, double tolerance,
        integrators::Integrator technique, const std::vector<int>& steps)
    {
        std::vector<StepToleranceRow> rows;
        rows.reserve(steps.size());

        auto changeLambda = [](double failure2N, double failureN) -> double
            {
                if (failure2N <= 0.0 || failureN <= 0.0)
                    return -1.0;

                return std::abs(failure2N - failureN) / failure2N;
            };

        for (size_t i{}; i < steps.size(); ++i)
        {
            StepToleranceRow row{};
            row.stepCount = steps[i];

            for (size_t ph{ 0 }; ph < PhaseChecks.size(); ++ph)
            {
                row.failureDistance[ph] = FailureDistanceBinarySearch(mu, PhaseChecks[ph], tPropagation, steps[i], tolerance, technique).maxRelativeDeviation;

                if (i > 0) // Ignore first row
                {
                    row.failureChange[ph] = changeLambda(row.failureDistance[ph], rows[i-1].failureDistance[ph]);
                }
            }

            rows.push_back(row);
        }

        return rows;
    }
}