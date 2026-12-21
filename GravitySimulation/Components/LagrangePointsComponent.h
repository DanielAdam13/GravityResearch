#pragma once
#include "Components/Component.h"
#include "Observer.h" // For debug show/hide

#include "glm/glm.hpp"
#include <SDL3/SDL.h>

namespace gravity
{
	class CelestialBodyComponent;

	/*
	* SDL debug visualization of all 5 Lagrange Points.
	* Using the physics helper function LagrangePoint.
	*/
	class LagrangePointsComponent final : public ge::Component, public ge::IObserver
	{
	public:
		// ---- TYPE IDENTIFIER ----
		// Every Train Instance shares the same component type ID
		static constexpr ge::ComponentTypeID StaticTypeID{ 5 };

		LagrangePointsComponent(ge::GameObject* owner, double mu, CelestialBodyComponent* earth, CelestialBodyComponent* moon);

		virtual void UpdateComponent(float) override {}
		virtual void FixedUpdateComponent(float) override {}
		virtual void RenderComponent() const override;

		// For debug show/hide
		void Notify(int eventId, ge::GameObject*) override;

	private:
		double m_Mu;
		CelestialBodyComponent* m_Earth;
		CelestialBodyComponent* m_Moon;

		glm::dvec2 CalculateWorldPosition(const glm::dvec2& localPoint) const;

		void DrawMarker(const glm::dvec2& position, const SDL_Color& color) const;

		static constexpr SDL_Color m_DrawColor{ 255, 80, 80, 255 };

		bool m_Visible{ true };
	};
}