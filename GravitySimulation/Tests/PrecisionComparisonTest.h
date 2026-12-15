#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <numbers>

#include "Scenario.h"

namespace gravity
{
    struct PrecisionRow 
    { 
        double r0;
        double devDouble;
        double devFloat; 
    };

    // Small orbits need many steps as proven before. 
    // Float’s rounding errors accumulate into a phase error which double MaxRelativeDeviation reads as a model difference!
    inline std::vector<PrecisionRow> RunPrecisionComparison(double mu, double phase, double tPropagation,
        int stepsPerLocal, const std::vector<double>& radii)
    {
        std::vector<PrecisionRow> rows;
        for (const double r0 : radii)
        {
            const Scenario sc{ r0, phase };
            rows.push_back({ r0, search::MaxRelativeDeviation<double>(mu, sc, tPropagation, stepsPerLocal, integrators::Integrator::Rk4).maxRelativeDeviation,
                                 search::MaxRelativeDeviation<float>(mu, sc, tPropagation, stepsPerLocal, integrators::Integrator::Rk4).maxRelativeDeviation });
        }
        return rows;
    }
}