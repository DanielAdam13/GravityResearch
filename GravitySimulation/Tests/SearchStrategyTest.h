#pragma once
#include "FailureSearch.h"

#include <vector>
#include <cstdint>

namespace gravity
{
    struct SearchStrategyRow
    {
        double relativeResolution; // To be compared by

        double failureDistance;
        std::uint64_t searchTrajectories;
        std::uint64_t searchDerivatives;
    };
    

    // Decide on the search strategy - does not change any of the:
    // equations, integrator, precision, initial phase, propagation time and steps per local period
    inline std::vector<SearchStrategyRow> RunSearchStrategyTest(double mu, double tPropagation, double tolerance, 
        integrators::Integrator technique, int stepsPerLocal,
        search::SearchStrategy strategy, const std::vector<double>& resolutions)
    {
        std::vector<SearchStrategyRow> rows;
        rows.reserve(resolutions.size());

        constexpr double PhaseCheck{ 0.0 };

        for (double resolution : resolutions)
        {
            SearchStrategyRow row{};
            row.relativeResolution = resolution;

            search::DeviationResult result{};

            switch (strategy)
            {
            case gravity::search::SearchStrategy::Bisection:
                result = search::FailureDistanceBinarySearch(mu, PhaseCheck, tPropagation, stepsPerLocal, tolerance,
                    technique, resolution);
                break;
            case gravity::search::SearchStrategy::UniformFromBelow:
                result = search::FailureDistanceUniformSearch(mu, PhaseCheck, tPropagation, stepsPerLocal, tolerance,
                    technique, resolution);
                break;
            case gravity::search::SearchStrategy::UniformFromAbove:
                result = search::FailureDistanceUniformFromAboveSearch(mu, PhaseCheck, tPropagation, stepsPerLocal, tolerance,
                    technique, resolution);
                break;
            }

            row.failureDistance = result.maxRelativeDeviation;
            row.searchDerivatives = result.derivativeEvaluations;
            row.searchTrajectories = result.trajectoryEvaluations;

            rows.push_back(row);
        }

        return rows;
    }
}