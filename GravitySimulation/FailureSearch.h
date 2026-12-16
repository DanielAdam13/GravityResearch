#pragma once
#include "Scenario.h"

#include <glm/glm.hpp>
#include <cmath>
#include <numbers>
#include <cstdint>

namespace gravity
{
	namespace search
	{
		enum class SearchStrategy
		{
			Bisection,
			UniformFromBelow, // from smaller radii upward
			UniformFromAbove // from larger radii downard
		};

		struct DeviationResult
		{
			double maxRelativeDeviation; // Falure Distance
			std::uint64_t derivativeEvaluations; // How many equations to reach - H2
			std::uint64_t trajectoryEvaluations; // How many times has MaxRelativeDeviation been called?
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
			result.trajectoryEvaluations = 1;

			return result;
		}

		// Returns smallest r0 where deviation exceeds tolerance.
		// !!! Valid because in double the deviation grows monotonically with r0 !!!
		// For float this would not be valid since it changes eratically.
		inline DeviationResult FailureDistanceBinarySearch(double mu, double phase, double tPropagation, int stepsPerLocal, double tolerance,
			integrators::Integrator technique, double relativeResolution = 1e-6,
			double lowLimit = 0.02, double highLimit = 0.6, double ratio = 1.1)
		{
			std::uint64_t totalDerivatives{ 0 };
			std::uint64_t totalTrajectories{ 0 };

			// Max Relative deviation for a radius r0
			auto dev = [&](double r0) { return MaxRelativeDeviation<double>(mu, { r0, phase }, tPropagation, stepsPerLocal, technique); };

			double fail{ highLimit };

			const auto resultInitial{ dev(fail) };
			double minDev{ resultInitial.maxRelativeDeviation };
			totalDerivatives += resultInitial.derivativeEvaluations;
			totalTrajectories += resultInitial.trajectoryEvaluations;

			// If deviation is already below the tolerance:
			if (minDev <= tolerance)
				return { -1.0, totalDerivatives, totalTrajectories, minDev }; // Beyond range

			double pass{ -1.0 };

			// !!!
			// Scan to set correct pass and fail
			// !!!
			for (double r{ highLimit / ratio }; r >= lowLimit; r /= ratio)
			{
				const auto result{ dev(r) };
				const double d{ result.maxRelativeDeviation };
				totalDerivatives += result.derivativeEvaluations;
				totalTrajectories += result.trajectoryEvaluations;

				minDev = std::min(minDev, d); // Store min dev

				// Stop at first deviation where r0 < tolerance
				if (d <= tolerance)
				{
					pass = r;
					break;
				}

				// Set new fail to the first r0 where it is JUST bigger than tolerance
				fail = r;
			}

			// Never passes: integration error dominates
			if (pass < 0.0)
				return { 0.0, totalDerivatives, totalTrajectories, minDev }; 

			// Bisection in log(r0) and return the midpoint
			for (int i{ 0 }; i < 60 && fail / pass > 1.0 + relativeResolution; ++i)
			{
				const double midr0{ std::sqrt(pass * fail) };

				const auto result{ dev(midr0) };
				totalDerivatives += result.derivativeEvaluations;
				totalTrajectories += result.trajectoryEvaluations;

				// Update fail to new found deviation just > tolerance
				if (result.maxRelativeDeviation > tolerance)
					fail = midr0;
				// Update pass to new found deviation justt < tolerance
				else
					pass = midr0;
			}

			return { /* max relative deviation*/std::sqrt(pass * fail),
				/* derivative evaluations */ totalDerivatives, /* trajectories */ totalTrajectories,
				/* smallest deviation */ minDev };
		}

		inline DeviationResult FailureDistanceUniformSearch(double mu, double phase, double tPropagation, int stepsPerLocal, double tolerance,
			integrators::Integrator technique, double relativeResolution = 1e-6,
			double lowLimit = 0.02, double highLimit = 0.6)
		{
			std::uint64_t totalDerivatives{ 0 };
			std::uint64_t totalTrajectories{ 0 };

			// Max Relative deviation for a radius r0
			auto dev = [&](double r0)
				{
					return MaxRelativeDeviation<double>(mu, { r0, phase }, tPropagation, stepsPerLocal, technique);
				};

			const auto lowDevResult{ dev(lowLimit) };
			const double lowDev{ lowDevResult.maxRelativeDeviation };
			totalDerivatives += lowDevResult.derivativeEvaluations;
			totalTrajectories += lowDevResult.trajectoryEvaluations;

			const auto highDevResult{ dev(highLimit) };
			const double highDev{ highDevResult.maxRelativeDeviation };
			totalDerivatives += highDevResult.derivativeEvaluations;
			totalTrajectories += highDevResult.trajectoryEvaluations;

			// Beyond range
			if (lowDev > tolerance || highDev < tolerance)
			{
				return { -1.0, totalDerivatives, totalTrajectories, 0.0 };
			}

			const double logRange{ std::log(highLimit / lowLimit) };
			const int intervals{ static_cast<int>(
				std::ceil(logRange / std::log(1.0 + relativeResolution))) };

			double previousR{ lowLimit };
			double previousD{ lowDev };

			for (int i{ 1 }; i <= intervals; ++i)
			{
				const double fraction{ static_cast<double>(i) / intervals };

				const double r{ lowLimit * std::exp(fraction * logRange) };

				const auto result{ dev(r) };
				const double d{ result.maxRelativeDeviation };
				totalDerivatives += result.derivativeEvaluations;
				totalTrajectories += result.trajectoryEvaluations;

				// First transtion from pass to fail
				if (d > tolerance)
				{
					return { std::sqrt(previousR * r), totalDerivatives, totalTrajectories, std::min(previousD, d) };
				}

				previousR = r;
				previousD = d;
			}

			// Undetermined, intergation error dominates
			return { 0.0, totalDerivatives, totalTrajectories, 0.0 };
		}

		inline DeviationResult FailureDistanceUniformFromAboveSearch(double mu, double phase, double tPropagation, int stepsPerLocal, double tolerance,
			integrators::Integrator technique, double relativeResolution = 1e-6,
			double lowLimit = 0.02, double highLimit = 0.6)
		{
			std::uint64_t totalDerivatives{ 0 };
			std::uint64_t totalTrajectories{ 0 };

			auto dev = [&](double r0)
				{
					const auto result{ MaxRelativeDeviation<double>(mu, { r0, phase }, tPropagation, stepsPerLocal, technique) };
					totalDerivatives += result.derivativeEvaluations;
					totalTrajectories += result.trajectoryEvaluations;
					return result.maxRelativeDeviation;
				};

			const double logStep{ std::log(1.0 + relativeResolution) };

			double fail{ highLimit };
			double minDev{ dev(fail) };

			// Beyond range
			if (minDev <= tolerance)
				return { -1.0, totalDerivatives, totalTrajectories, minDev };

			for (long long i{ 1 }; ; ++i)
			{
				const double r{ highLimit * std::exp(-static_cast<double>(i) * logStep) };
				if (r < lowLimit)
					break;

				const double d{ dev(r) };
				minDev = std::min(minDev, d);

				// First pass found, searching from "above" (function)
				if (d <= tolerance)
					return { std::sqrt(r * fail), totalDerivatives, totalTrajectories, minDev };

				// Else store fail
				fail = r;
			}

			// Undetermined, intergation error dominates
			return { 0.0, totalDerivatives, totalTrajectories, minDev };
		}
	}
}