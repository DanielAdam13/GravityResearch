#pragma once

#include "Scenario.h"
#include "PhysicsHelpers.h"

#include <vector>
#include <array>
#include <numbers>
#include <cstdint>

namespace gravity
{
    struct IntergratorEvaluationRow
    {
        int stepCount;
        double failureDistance;
        double failureChange;
        double minFailureDistance;
        std::uint64_t evaluationCount;
    };

    inline constexpr double PhaseCheck{ 0.0 };

    // Decide on the step count per local orbit:
    // At what point the returned Failure Distance is < [tolerance] for step count of N and 2N?
    inline std::vector<IntergratorEvaluationRow> RunIntegratorTest(double mu, double tPropagation, double tolerance,
        integrators::Integrator technique, const std::vector<int>& steps)
    {
        std::vector<IntergratorEvaluationRow> rows;
        rows.reserve(steps.size());

        auto changeLambda = [](double failure2N, double failureN) -> double
            {
                if (failure2N <= 0.0 || failureN <= 0.0)
                    return -1.0;

                return std::abs(failure2N - failureN) / failure2N;
            };

        for (size_t i{}; i < steps.size(); ++i)
        {
            IntergratorEvaluationRow row{};
            row.stepCount = steps[i];

            auto deviationResult{ FailureDistanceBinarySearch(mu, PhaseCheck, tPropagation, steps[i], tolerance, technique) };
            row.failureDistance = deviationResult.maxRelativeDeviation;
            row.evaluationCount = deviationResult.derivativeEvaluations;
            row.minFailureDistance = deviationResult.minDeviation;

            if (i > 0) // Ignore first row
            {
                row.failureChange = changeLambda(row.failureDistance, rows[i - 1].failureDistance);
            }

            rows.push_back(row);
        }

        return rows;
    }
}