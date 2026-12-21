#pragma once
#include <glm/glm.hpp>
#include <numbers>
#include <cmath>

namespace gravity
{
	template <typename T>
	using Vec2 = glm::vec<2, T>;
	template <typename T>
	using Vec4 = glm::vec<4, T>;

	struct BodyData
	{
		std::string name;
		double mu; // Gravitational constant -> GM
		double radius; // Physical radius
	};

	template <typename T>
	struct State
	{
		Vec2<T> position;
		Vec2<T> velocity;

		State<T> operator+(const State<T>& other) const
		{
			return {
				position + other.position,
				velocity + other.velocity
			};
		}
	};

	template <typename To, typename From>
	State<To> CastState(const State<From>& s)
	{
		return {
			{ To(s.position.x), To(s.position.y) },
			{ To(s.velocity.x), To(s.velocity.y) }
		};
	}

	// Measurements (energy, Jacobi) are always computed in double
	template <typename T>
	inline glm::dvec4 ToDouble(const State<T>& s) noexcept
	{
		return { static_cast<double>(s.position.x), static_cast<double>(s.position.y),
				 static_cast<double>(s.velocity.x), static_cast<double>(s.velocity.y) };
	}

	namespace integrators
	{
		enum class Integrator
		{
			Euler,
			Rk4
		};

		// The Rk4 formula:
		// input y -> current state 
		// output y' -> new state
		template <typename T, typename Deriv>
		Vec4<T> Rk4(const Vec4<T>& y, T h, Deriv&& f)
		{
			const T half{ T(0.5) };

			const Vec4<T> k1{ f(y) }; // beginning
			const Vec4<T> k2{ f(y + (half * h) * k1) }; // midpoint, using k1
			const Vec4<T> k3{ f(y + (half * h) * k2) }; // midpoint, using k2
			const Vec4<T> k4{ f(y + h * k3) }; // end, suing k3

			const Vec4<T> newY{ y + (h / T(6)) * (k1 + T(2) * k2 + T(2) * k3 + k4) };

			return newY;
		}

		// The Euler integrator:
		// state0 + intervals * change = state1
		template<typename T, typename Deriv>
		Vec4<T> Euler(const Vec4<T>& y, T h, Deriv&& f)
		{
			return y + h * f(y);
		}

		// Euler uses only 1 simple evalutaions where Rk4 makes 4.
		inline constexpr int StagesPerStep(Integrator intTechnique)
		{
			return intTechnique == Integrator::Euler ? 1 : 4;
		}
	}

	namespace helpers
	{
		// Kepler's third law: T = 2pi * sqrt(a^3 / mu)
		// a is the simi-major axis which is the radius for a circular orbit
		inline double OrbitPeriod(double semiMajorAxis, double mu) noexcept
		{
			return 2.0 * std::numbers::pi * std::sqrt(semiMajorAxis * semiMajorAxis * semiMajorAxis / mu);
		}

		// The radius for circular orbit
		inline double SemiMajorAxis(const glm::dvec4& s, double mu) noexcept
		{
			const glm::dvec2 pos{ s.x, s.y };
			const glm::dvec2 vel{ s.z, s.w };
			const double r{ glm::length(pos) };
			const double v2{ glm::dot(vel, vel) };
			const double invA{ 2.0 / r - v2 / mu };

			return 1.0 / invA;
		}

		// Conserved energy. E = v^2 / 2 - mu / r
		inline double SpecificEnergy(const glm::dvec4& s, double mu) noexcept
		{
			const glm::dvec2 pos{ s.x, s.y };
			const glm::dvec2 vel{ s.z, s.w };

			return 0.5 * glm::dot(vel, vel) - mu / glm::length(pos);
		}

		// Conserved energy of a three-body system.
		inline double Jacobi(const glm::dvec4& s, double massRatio) noexcept
		{
			const glm::dvec2 vel{ s.z, s.w };
			const double posX{ s.x };
			const double posY{ s.y };

			// Specific convention
			const double r1{ std::sqrt((posX + massRatio) * (posX + massRatio) + posY * posY) };
			const double r2{ std::sqrt((posX - 1.0 + massRatio) * (posX - 1.0 + massRatio) + posY * posY) };

			return posX * posX + posY * posY + 2.0 * (1.0 - massRatio) / r1 + 2.0 * massRatio / r2 -
				glm::dot(vel, vel);
		}

		inline long long StepCount(double mu, double r0, double tProp, int stepsPerLocalPeriod)
		{
			// Kepler's third law:
			// T_loc = 2pi * r0^1.5 / sqrt(1?mu)
			const double tLocal{ 2.0 * std::numbers::pi * std::pow(r0, 1.5) / std::sqrt(1.0 - mu) };

			// Steps n = ceil(tPropagation / (T_loc / N))
			const long long n{ static_cast<long long>(std::ceil(tProp / (tLocal / stepsPerLocalPeriod))) };

			return n;
		}

		inline glm::dvec2 LagrangePoint(int i, double mu) // index from 1...5
		{
			if (i == 4)
				return { 0.5 - mu, std::sqrt(3.0) / 2.0 };
			if (i == 5)
				return { 0.5 - mu, -std::sqrt(3.0) / 2.0 };

			auto ax = [mu](double x)
				{
					const double d1{ x + mu };
					const double d2{ x - 1.0 + mu };
					return x - (1.0 - mu) * d1 / std::abs(d1 * d1 * d1) - mu * d2 / std::abs(d2 * d2 * d2);
				};

			constexpr double e{ 1e-9 };
			double lo{};
			double hi{};

			if(i == 1) // Between the bodies
			{ 
				lo = -mu + e;
				hi = 1.0 - mu - e;
			}
			if (i == 2) // Beyond the Moon
			{
				lo = 1.0 - mu + e;
				hi = 2.0;
			}
			if (i == 3) // Beyond the Earth
			{
				lo = -2.0;
				hi = -mu - e; 
			}

			for (int k{ 0 }; k < 200; ++k)
			{
				const double mid{ 0.5 * (lo + hi) };
				if (ax(lo) * ax(hi) <= 0.0)
					hi = mid;
				else
					lo = mid;
			}

			return { 0.5 * (lo + hi),0.0 };
		}
	}
}