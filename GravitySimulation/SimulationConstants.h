#pragma once
#include "Scenario.h"
#include "DisplayFrames.h"

#include <numbers>

namespace gravity
{
	namespace simConstants
	{
		static constexpr double WorldPerSimUnit{ 200.0 };  // 1 normalized distance = 200 world units at zoom 1
		static constexpr double PrimaryPeriodT{ 2 * std::numbers::pi_v<double> };
		static constexpr int StepsPerPrimaryPeriod{ 800 }; // !!!

		static constexpr Scenario StartingScenario{ 0.3, 0.0 }; // r0, phase
		static constexpr displayFrames::ViewFrame CoordinateViewFrame{ displayFrames::ViewFrame::EarthInertial };

		inline constexpr double BodyDisplayExaggeration{ 10.0 };
		inline constexpr float  MinBodyDiameterWorld{ 8.f }; // Keeps tiny things visible
	}

	namespace physConstants
	{
		inline constexpr double EarthMoonDistanceKm{ 384400.0 }; // Length unit of the PCR3BP
		inline constexpr double EarthRadiusKm{ 6378.137 };
		inline constexpr double MoonRadiusKm{ 1737.4 };

		static constexpr double EarthMu{ 398600.435507 };
		static constexpr double MoonMu{ 4902.800118 };
	}
}