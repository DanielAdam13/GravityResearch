#pragma once
#include "PhysicsHelpers.h"
#include "PhysicsModels.h"

#include <glm/glm.hpp>
#include <cmath>
#include <numbers>
#include <cstdint>

namespace gravity
{
	struct Scenario
	{
		double r0;
		double phase; // angle from Earth-Moon line
	};

	// Two-body start - Earth-centred inertial frame
	// -> pos = r0*(cos, sin)
	// -> vel = vc*(-sin, cos)
	inline State<double> TwoBodyStart(const Scenario& sc, double massRatio)
	{
		// vc = sqrt((1-mu)/r0)
		const double vc{ std::sqrt((1.0 - massRatio) / sc.r0) }; // Uses earth's grav param: 1 - mu

		const glm::dvec2 pos{ sc.r0 * std::cos(sc.phase), sc.r0 * std::sin(sc.phase) };
		const glm::dvec2 vel{ -vc * std::sin(sc.phase), vc * std::cos(sc.phase) };

		return { pos, vel };
	}


	// PCR3BP start - origin at barycenter!!!
	// -> pos = r0 * (cos, sin)
	// -> vel = vc * (-sin, cos)
	inline State<double> Pcr3bpStart(const Scenario& sc, double massRatio)
	{
		const State<double> relativeStart{ TwoBodyStart(sc, massRatio) };

		// x = r0 * cos(phase) - mu,  y = r0 * sin(phase)
		const glm::dvec2 pos{ relativeStart.position.x - massRatio, relativeStart.position.y };

		// vx = -vc * sin(phase) + posy, vy = vc * cos(phase) - (posx + mu)
		const glm::dvec2 vel{ relativeStart.velocity.x + pos.y, relativeStart.velocity.y - (pos.x + massRatio) };

		return { pos, vel };
	}

	// Converting a PCR3BP state to Earth-Centered coordinates
	// (Redoing Pcr3bpStart's output to its initial relativeStart)
	inline State<double> RotatingToEathCentered(const State<double>& state, double massRatio, double t)
	{
		const double px{ state.position.x + massRatio };
		const double py{ state.position.y };
		const double vx{ state.velocity.x - state.position.y };
		const double vy{ state.velocity.y + state.position.x + massRatio };

		const glm::dvec2 pos{ std::cos(t) * px - std::sin(t) * py, std::sin(t) * px + std::cos(t) * py };
		const glm::dvec2 vel{ std::cos(t) * vx - std::sin(t) * vy, std::sin(t) * vx + std::cos(t) * vy };

		return { pos,  vel };
	}

	struct DeviationResult
	{
		double maxRelativeDeviation; // Falure Distance
		std::uint64_t derivativeEvaluations; // How many equations to reach - H2
		double minDeviation;
	};

	// Comparing both models' current state's position at the same:
	// - Time -> tPropagation
	// - Steps
	// - Step Size (time interval h)
	// Output: Failure Distance
	template<typename T>
	DeviationResult MaxRelativeDeviation(double mu, const Scenario& scenario, double tPropagation, int stepsPerLocalPeriod, integrators::Integrator technique)
	{
		DeviationResult result{};

		const Pcr3bp<T> pcrModel{ static_cast<T>(mu) };
		const TwoBody<T> tbModel{ static_cast<T>(1.0 - mu) }; // 1 - mu is the Earth's grav param

		// T_loc = 2pi * r0^1.5 / sqrt(1−mu)
		// Steps n = ceil(tPropagation / (T_loc / N))
		const long long stepCount{ helpers::StepCount(mu, scenario.r0, tPropagation, stepsPerLocalPeriod) };
		
		// Step size h(interval) = tPropagation / n(step count)
		const T h{ static_cast<T>(tPropagation / stepCount) };
		const double hDouble{ static_cast<double>(h) }; // Real time period in physics

		State<T> statePcr{ CastState<T>(Pcr3bpStart(scenario, mu)) };
		State<T> stateTb{ CastState<T>(TwoBodyStart(scenario, mu)) };

		double maxDeviation{ 0.0 };
		// steps?
		for (long long i{ 1 }; i <= stepCount; ++i)
		{
			statePcr = pcrModel.Step(statePcr, h, technique);
			stateTb = tbModel.Step(stateTb, h, technique);
			/*statePcr = pcrModel.Rk4Step(statePcr, h);
			stateTb = tbModel.Rk4Step(stateTb, h);*/

			const State<double> converted{ RotatingToEathCentered(CastState<double>(statePcr), mu, i * hDouble) };
			const State<double> two2{ CastState<double>(stateTb) };
			maxDeviation = std::max(maxDeviation, glm::length(converted.position - two2.position));
		}
		
		result.maxRelativeDeviation = maxDeviation / scenario.r0;
		// steps * stages * 2
		result.derivativeEvaluations = stepCount * integrators::StagesPerStep(technique) * 2;

		return result;
	}

	// Returns smallest r0 where deviation exceeds tolerance.
	// !!! Valid because in double the deviation grows monotonically with r0 !!!
	// For float this would not be valid since it changes eratically.
	inline DeviationResult FailureDistanceBinarySearch(double mu, double phase, double tPropagation, int stepsPerLocal, double tolerance,
		integrators::Integrator technique,
		double lowLimit = 0.02, double highLimit = 0.6, double ratio = 1.1)
	{
		// Max Relative deviation for a radius r0
		auto dev = [&](double r0) { return MaxRelativeDeviation<double>(mu, { r0, phase }, tPropagation, stepsPerLocal, technique); };

		double fail{ highLimit };
		double minDev{ dev(fail).maxRelativeDeviation };

		// If deviation is already below the tolerance:
		if (minDev < tolerance)
			return { -1.0, 0, minDev }; // Beyond range

		double pass{ -1.0 };

		// !!
		// Set new fail to the first r0 where it is JUST bigger than tolerance
		// Pass is the first r0 where r0 < tolerance
		for (double r{ highLimit / ratio }; r >= lowLimit; r /= ratio)
		{
			const double d{ dev(r).maxRelativeDeviation };
			minDev = std::min(minDev, d); // Store min dev

			// Stop at first deviation where r0 < tolerance
			if (d < tolerance) 
			{
				pass = r; 
				break;
			}
			fail = r;
		}

		if (pass < 0.0)
			return { 0.0, 0, minDev }; // Never passes: integration error dominates

		// Bisection in log(r0) and return the midpoint
		for (int i{ 0 }; i < 60 && fail / pass > 1.0 + 1e-6; ++i)
		{
			const double mid{ std::sqrt(pass * fail) };

			if (dev(mid).maxRelativeDeviation > tolerance)
				fail = mid;
			else
				pass = mid;
		}

		return { std::sqrt(pass * fail), dev(std::sqrt(pass * fail)).derivativeEvaluations, minDev };
	}
}
