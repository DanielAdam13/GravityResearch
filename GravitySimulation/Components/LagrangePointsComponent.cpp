#include "LagrangePointsComponent.h"
#include "Components/CelestialBodyComponent.h"
#include "SimulationConstants.h"
#include "PhysicsHelpers.h"
#include "SimulationComponent.h"

#include "Renderer.h"

#include <numbers>
#include <array>

gravity::LagrangePointsComponent::LagrangePointsComponent(ge::GameObject* owner, double mu, CelestialBodyComponent* earth, CelestialBodyComponent* moon)
	:ge::Component::Component(owner),
	m_Mu{ mu },
	m_Earth{ earth },
	m_Moon{ moon }
{
}

void gravity::LagrangePointsComponent::RenderComponent() const
{
	if (!m_Visible)
		return;

	if (!m_Earth || !m_Moon)
		return;
	
	for (int i{ 1 }; i <= 5; ++i)
	{
		// Sim coordinates
		const glm::dvec2 localPoint{ helpers::LagrangePoint(i, m_Mu) };

		// World coordinates
		const glm::dvec2 worldPosition{ CalculateWorldPosition(localPoint) };

		// SDL draws at screen
		DrawMarker(worldPosition, m_DrawColor);
	}
}

void gravity::LagrangePointsComponent::Notify(int eventId, ge::GameObject*)
{
	switch (static_cast<VisualizationEvent>(eventId))
	{
	case VisualizationEvent::ShowDebug:
		m_Visible = true;
		break;
	case VisualizationEvent::HideDebug:
		m_Visible = false;
		break;
	default:
		break;
	}
}

glm::dvec2 gravity::LagrangePointsComponent::CalculateWorldPosition(const glm::dvec2& localPoint) const
{
	const glm::dvec2 earthPos{ m_Earth->GetCurrentState().position };
	const glm::dvec2 moonPos{ m_Moon->GetCurrentState().position };

	const glm::dvec2 separation{ moonPos - earthPos };
	const double distance{ glm::length(separation) };
	const double angle{ std::atan2(separation.y, separation.x) };

	const double c{ std::cos(angle) };
	const double s{ std::sin(angle) };

	// Rotating the normalized Lagrange for the current Earth/Moon rotating system
	const glm::dvec2 rotated{
		c * (localPoint.x + m_Mu) - s * localPoint.y,
		 s * (localPoint.x + m_Mu) + c * localPoint.y };

	return earthPos + distance * rotated;

}

void gravity::LagrangePointsComponent::DrawMarker(const glm::dvec2& position, const SDL_Color& color) const
{
	auto& renderer{ ge::Renderer::GetInstance() };

	// Simulation coordinates -> world coordinates.
	const glm::vec2 worldPosition{
		static_cast<float>(position.x * simConstants::WorldPerSimUnit),
		static_cast<float>(-position.y * simConstants::WorldPerSimUnit)
	};

	const glm::vec2 screen{ renderer.WorldToScreen(worldPosition) };

	// DRAW
	// --------------------------
	SDL_Renderer* sdl{ renderer.GetSDLRenderer() };

	constexpr float radius{ 6.f };
	//constexpr float crossSize{ 9.f };

	SDL_SetRenderDrawColor(sdl, color.r, color.g, color.b, color.a);

	// Circle
	constexpr int segments{ 24 };
	std::array<SDL_FPoint, segments> circle;
	for (int i{}; i < segments; ++i)
	{
		const float angle{ static_cast<float>(2.0 * std::numbers::pi * i / segments) };

		circle[i] = {
			screen.x + radius * std::cos(angle),
			screen.y + radius * std::sin(angle) };
	}

	SDL_RenderLines(sdl, circle.data(), static_cast<int>(circle.size()));
	// --------------------------

}
