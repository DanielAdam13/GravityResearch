#pragma once
#include "ImGuiScene.h"

namespace gravity
{
	class GravitySimulationApp;
	class SimulationComponent;

	class SimulationHUDImGui final : public ge::ImGuiInstance
	{
	public:
		SimulationHUDImGui(GravitySimulationApp* app, SimulationComponent* simComp);
		~SimulationHUDImGui() override = default;

		void UpdateImGui(float) override {}
		void RenderImGui() override;

	private:
		GravitySimulationApp* m_App; // Cached ref

		SimulationComponent* m_SimComp;

		const double lo{ 0.01 };
		const double hi{ 5 };
	};
}