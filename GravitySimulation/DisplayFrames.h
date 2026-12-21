#pragma once
#include "Scenario.h"

#include <glm/glm.hpp>
#include <cmath>
#include <numbers>
#include <cstdint>

namespace gravity
{
	namespace displayFrames
	{
		enum class ViewFrame : int
		{
			Rotating = 0,
			Barycentric = 1,
			EarthInertial = 2 // Earth in center, every other Celestial Body moves relative to it
		};

		inline glm::dvec2 Rotate(const glm::dvec2& v, double time)
		{
			const double cosA{ std::cos(time) };
			const double sinA{ std::sin(time) };

			return { cosA * v.x - sinA * v.y, 
				sinA * v.x + cosA * v.y };
		}

		struct FramePositions 
		{
			glm::dvec2 earth;
			glm::dvec2 moon;
			glm::dvec2 pcrSat;
			glm::dvec2 twoBodySat;
		};

		inline FramePositions ToViewFrame(ViewFrame frame, double mu, double simTime,
			const glm::dvec2& pcrRotating, const glm::dvec2& twoBodyEarthInertial)
		{
			// Barycentric inertial
			const glm::dvec2 earthBary{ Rotate({ -mu, 0.0 }, simTime) };
			const glm::dvec2 moonBary{ Rotate({ 1.0 - mu, 0.0 }, simTime) };
			const glm::dvec2 pcrBary{ Rotate(pcrRotating, simTime) };
			const glm::dvec2 twoBodyBary{ twoBodyEarthInertial + earthBary };

			switch (frame)
			{
			case gravity::displayFrames::ViewFrame::Rotating:
				
				return { {-mu, 0.0}, {1.0 - mu, 0.0}, // Constant Earth/Moon
					pcrRotating, Rotate(twoBodyBary, -simTime) }; // PCR satellite stays, TwoBody needs to be in Rotating
				break;
			case gravity::displayFrames::ViewFrame::Barycentric:
				return { earthBary, moonBary, pcrBary, twoBodyBary }; // All in Barycentric
				break;
			case gravity::displayFrames::ViewFrame::EarthInertial:
				return { {0.0, 0.0}, moonBary - earthBary, // Earth in centre, Moon relative to Earth
					pcrBary - earthBary, twoBodyEarthInertial }; // Relative to Earth
				break;
			default:
				return {};
				break;
			}
		}
	}
}