#include "SimulationHUDImGui.h"
#include "Components/SimulationComponent.h"
#include "DisplayFrames.h"
#include "Scenario.h"

#include <imgui.h>

gravity::SimulationHUDImGui::SimulationHUDImGui(GravitySimulationApp* app, SimulationComponent* simComp)
	:m_App{ app },
	m_SimComp{ simComp }
{
}

void gravity::SimulationHUDImGui::RenderImGui()
{
	if (!m_App || !m_SimComp)
		return;

	ImGui::Begin("Simulation HUD");

	// -----------------------------------------------------------------
	// Visualization toggles
	// -----------------------------------------------------------------
	ImGui::Spacing();
	ImGui::TextUnformatted("Simulation HUD");
	ImGui::Separator();

	if (ImGui::Button("Reset"))
	{
		m_SimComp->Reset();
	}

	double scale{ m_SimComp->GetTimeScale() };
	if (ImGui::SliderScalar("time scale (sim units/s)", ImGuiDataType_Double, &scale, &lo, &hi, "%.3f", ImGuiSliderFlags_Logarithmic))
	{
		m_SimComp->SetTimeScale(scale);
	}

	// -------------------------------------------------------------
	// Simulation configuration
	// -------------------------------------------------------------
	ImGui::Spacing();
	ImGui::Spacing();
	ImGui::Separator();
	ImGui::TextUnformatted("Simulation Configuration");

	// Scenario
	// -------------------------------------------------------------
	Scenario scenario{ m_SimComp->GetScenario() };

	bool scenarioChanged{ false };

	scenarioChanged |= ImGui::InputDouble("Initial radius (r0)", &scenario.r0,
		0.01, 0.1, "%.6f");

	scenarioChanged |= ImGui::InputDouble("Initial phase (rad)", &scenario.phase,
		0.01, 0.1, "%.6f");

	if (scenarioChanged)
	{
		m_SimComp->SetScenario(scenario, static_cast<int>(m_SimComp->GetStepsPerLocal()));
	}

	// Steps per primary period
	// -------------------------------------------------------------
	int steps{ static_cast<int>(m_SimComp->GetStepsPerLocal()) };

	if (ImGui::InputInt( "Steps per primary period", &steps,
		25, 10'000))
	{
		steps = (steps < 1) ? 1 : steps;

		m_SimComp->SetScenario(m_SimComp->GetScenario(), steps);
	}

	// View Frame
	// -------------------------------------------------------------
	int frameIndex{ static_cast<int>(m_SimComp->GetViewFrame()) };

	const char* viewFrames[] =
	{
		"Rotating",
		"Barycentric Frame",
		"Earth-Centered Frame"
	};

	if (ImGui::Combo("View Frame", &frameIndex,
		viewFrames, IM_ARRAYSIZE(viewFrames)))
	{
		m_SimComp->SetViewFrame(static_cast<displayFrames::ViewFrame>(frameIndex));
	}

	ImGui::Spacing();

	bool showDebug{ m_SimComp->GetShowDebug() };

	if (ImGui::Checkbox("Show Debug", &showDebug))
	{
		m_SimComp->SetShowDebug(showDebug);
	}

	ImGui::End();
}
