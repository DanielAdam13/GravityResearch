#include "SimulationHUDImGui.h"
#include "GravitySimulationApp.h"

#include <imgui.h>
#include <array>
#include <cstdlib>

gravity::SimulationHUDImGui::SimulationHUDImGui(GravitySimulationApp* app)
	:m_App{ app }
{
}

void gravity::SimulationHUDImGui::RenderImGui()
{
	if (!m_App)
		return;

	ImGui::Begin("(supporting H1) Double vs Float numerical errors");

	// -----------------------------------------------------------------
	// Visualization toggles
	// -----------------------------------------------------------------
	ImGui::Spacing();
	ImGui::TextUnformatted("Integrator test: steps per orbit (RK4, circular two-body orbit)");
	ImGui::Separator();

	ImGui::InputDouble("mu", &m_TestMu, 0.0, 0.0, "%.4f");
	ImGui::InputDouble("radius", &m_TestRadius, 0.0, 0.0, "%.4f");

	// Only on the button press
	if (ImGui::Button("Run test") && m_TestMu > 0.0 && m_TestRadius > 0.0)
	{
		m_DoubleRows = gravity::RunPrecisionErrorTest<double>(m_TestMu, m_TestRadius, 
			m_StepsChecks, m_OrbitCountChecks);
		m_FloatRows = gravity::RunPrecisionErrorTest<float>(m_TestMu, m_TestRadius, 
			m_StepsChecks, m_OrbitCountChecks);
	}

	if (!m_DoubleRows.empty() && !m_FloatRows.empty())
	{
		ImGui::TextUnformatted("DOUBLE");

		if (ImGui::BeginTable("convergenceD", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("Steps/orbit");
			ImGui::TableSetupColumn("Orbits");
			ImGui::TableSetupColumn("Radius error");
			ImGui::TableSetupColumn("Position error");
			ImGui::TableSetupColumn("Energy drift");
			ImGui::TableHeadersRow();

			for (const auto& row : m_DoubleRows)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::Text("%d", row.stepsPerOrbit);
				ImGui::TableNextColumn(); ImGui::Text("%d", row.orbits);
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.radiusError);
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.positionError);
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.energyDrift);
			}
			ImGui::EndTable();
		}

		ImGui::TextUnformatted("FLOAT");

		if (ImGui::BeginTable("convergenceF", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("Steps/orbit");
			ImGui::TableSetupColumn("Orbits");
			ImGui::TableSetupColumn("Radius error");
			ImGui::TableSetupColumn("Position error");
			ImGui::TableSetupColumn("Energy drift");
			ImGui::TableHeadersRow();

			for (const auto& row : m_FloatRows)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::Text("%d", row.stepsPerOrbit);
				ImGui::TableNextColumn(); ImGui::Text("%d", row.orbits);
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.radiusError);
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.positionError);
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.energyDrift);
			}
			ImGui::EndTable();
		}
	}


	ImGui::End();
}

gravity::SimulationHUDImGui2::SimulationHUDImGui2(GravitySimulationApp* app)
	:m_App{ app },
	m_TestMu{ physConstants::MoonMu / (physConstants::EarthMu + physConstants::MoonMu) }
{
}

void gravity::SimulationHUDImGui2::RenderImGui()
{
	if (!m_App)
		return;

	ImGui::Begin("(optional for H1) Checkpoints");

	// -----------------------------------------------------------------
	// Visualization toggles
	// -----------------------------------------------------------------
	ImGui::Spacing();
	ImGui::TextUnformatted("Checkpoints test");
	ImGui::Separator();

	ImGui::InputDouble("mass ratio (Moon / (Moon + Earth))", &m_TestMu, 0.0, 0.0, "%.9f");

	// Only on the button press
	if (ImGui::Button("Run test") && m_TestMu > 0.0 && m_TestMu < 0.5)
	{
		m_CheckpointRows = RunCheckpoints(m_TestMu);
	}

	if (!m_CheckpointRows.empty())
	{
		if (ImGui::BeginTable("checkpoint_table", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("Name");
			ImGui::TableSetupColumn("Value");
			ImGui::TableSetupColumn("Limit");
			ImGui::TableSetupColumn("Pass");
			ImGui::TableHeadersRow();

			for (const auto& row : m_CheckpointRows)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::Text("%s", row.name.c_str());
				ImGui::TableNextColumn(); ImGui::Text("%.3e", row.value);
				ImGui::TableNextColumn(); ImGui::Text("%.3e", row.limit);
				ImGui::TableNextColumn(); ImGui::Text("%s", row.pass ? "PASS" : "FAIL");;
			}
			ImGui::EndTable();
		}
	}

	ImGui::End();
}

gravity::SimulationHUDImGui3::SimulationHUDImGui3(GravitySimulationApp* app)
	:m_App{ app }
{
}

void gravity::SimulationHUDImGui3::RenderImGui()
{
	if (!m_App)
		return;

	ImGui::Begin("(supporting H1) Precision test");

	// -----------------------------------------------------------------
	// Visualization toggles
	// -----------------------------------------------------------------
	ImGui::Spacing();
	ImGui::TextUnformatted("Double vs Float precision test");
	ImGui::Separator();

	ImGui::InputDouble("mass ratio", &m_TestMu, 0.0, 0.0, "%.9f");
	ImGui::InputDouble("phase", &m_TestPhase, 0.0, 0.0, "%.3f");
	ImGui::InputInt("steps per local period", &m_TestStepsPerLocal, 0, 0);
	m_TestStepsPerLocal = std::max(m_TestStepsPerLocal, 10);

	// Only on the button press
	if (ImGui::Button("Run test") && m_TestMu > 0.0)
	{
		m_PrecisionRows = RunPrecisionComparison(m_TestMu, m_TestPhase, m_TestTProp, m_TestStepsPerLocal, 
			m_RadiiChecks);
	}

	if (!m_PrecisionRows.empty())
	{
		if (ImGui::BeginTable("precision_table", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("r0/Start Radius");
			ImGui::TableSetupColumn("Double deviation");
			ImGui::TableSetupColumn("Float deviation");
			ImGui::TableHeadersRow();

			for (const auto& row : m_PrecisionRows)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::Text("%.3f", row.r0);
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.devDouble);
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.devFloat);

			}
			ImGui::EndTable();
		}
	}

	ImGui::End();
}

gravity::SimulationHUDImGui4::SimulationHUDImGui4(GravitySimulationApp* app)
	:m_App{ app }
{
}

void gravity::SimulationHUDImGui4::RenderImGui()
{
	if (!m_App)
		return;

	ImGui::Begin("(H1) Step Tolerance test");

	// -----------------------------------------------------------------
	// Visualization toggles
	// -----------------------------------------------------------------
	ImGui::Spacing();
	ImGui::TextUnformatted("At what number of steps per local orbital period N does doubling the step count change the determined failure distance by less than [tolerance]?");
	ImGui::Separator();

	ImGui::InputDouble("tolerance", &m_TestTolerance, 0.0, 0.0, "%.4f");
	

	// Only on the button press
	if (ImGui::Button("Run test") && m_TestMu > 0.0)
	{
		m_StepToleranceRows = RunStepToleranceTest(m_TestMu, m_TestTProp, m_TestTolerance, gravity::integrators::Integrator::Rk4, 
			m_StepsChecks );
	}

	if (!m_StepToleranceRows.empty())
	{
		// Show if failure distance is valid (look at FailureDistanceBinarySearch())
		// r_f < 0 -> beyond the tolerance -> we don't care
		// r_f = 0 -> beyond rolerance even at lo(integration error) -> early out
		auto showFailure = [](double rf, double change)
			{
				if (rf < 0.0)
					ImGui::TextUnformatted("beyond range");
				else if (rf == 0.0)
					ImGui::TextUnformatted("undetermined"); // Fails even at the smallest radius
				else
				{
					if(change < 0.0)
						ImGui::Text("%.5f", rf);
					else
						ImGui::Text("%.5f (%.4f%%)", rf, change * 100.0);
				}
			};

		if (ImGui::BeginTable("stepTolerance1%", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("N(steps)");
			ImGui::TableSetupColumn("phase = 0");
			ImGui::TableSetupColumn("phase = pi / 2");
			ImGui::TableSetupColumn("phase = pi");
			ImGui::TableSetupColumn("phase = 3pi/2");
			ImGui::TableHeadersRow();

			for (const auto& row : m_StepToleranceRows)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::Text("%d", row.stepCount);
				for (size_t p{ 0 }; p < 4; ++p)
				{
					ImGui::TableNextColumn();
					showFailure(row.failureDistance[p], row.failureChange[p]);
				}
			}
			ImGui::EndTable();
		}
	}

	ImGui::End();
}

gravity::SimulationHUDImGui5::SimulationHUDImGui5(GravitySimulationApp* app)
	:m_App{ app }
{
}

void gravity::SimulationHUDImGui5::RenderImGui()
{
	if (!m_App)
		return;

	ImGui::Begin("(H2) Intergrator test: Rk4 vs Euler");

	// -----------------------------------------------------------------
	// Visualization toggles
	// -----------------------------------------------------------------
	ImGui::Spacing();
	ImGui::TextUnformatted("Does the Rk4 integrator technique need less evaluations to get withing [tolerance] compared to a basic Euler technique?");
	ImGui::Separator();

	ImGui::InputDouble("tolerance", &m_TestTolerance, 0.0, 0.0, "%.4f");

	

	// Only on the button press
	if (ImGui::Button("Run test") && m_TestMu > 0.0)
	{
		m_IntegratorEvaluationRowsRk4 = RunIntegratorTest(m_TestMu, m_TestTProp, m_TestTolerance, integrators::Integrator::Rk4, 
			m_StepsR);
		m_IntegratorEvaluationRowsEuler = RunIntegratorTest(m_TestMu, m_TestTProp, m_TestTolerance, integrators::Integrator::Euler, 
			m_StepsE);
	}

	if (!m_IntegratorEvaluationRowsEuler.empty() && !m_IntegratorEvaluationRowsRk4.empty())
	{
		const double referenceRk4{ m_IntegratorEvaluationRowsRk4[5].failureDistance };
		// Show if failure distance is valid (look at FailureDistanceBinarySearch())
		// r_f < 0 -> beyond the tolerance -> we don't care
		// r_f = 0 -> beyond rolerance even at lo(integration error) -> early out
		auto showIntegratorFailure = [referenceRk4](double rf, double minDev)
			{
				const double diffFromReferencePerc{ std::abs(referenceRk4 - rf) / referenceRk4 };

				if (rf < 0.0)
					ImGui::TextUnformatted("beyond range");
				else if (rf == 0.0)
					ImGui::Text("undetermined (min D = %.1e)", minDev); // Fails even at the smallest radius
				else
				{
					ImGui::Text("%.5f (%.4f%%)", rf, diffFromReferencePerc * 100.0);
				}
			};

		if (ImGui::BeginTable("integratorEvaluations", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("Integrator");
			ImGui::TableSetupColumn("N");
			ImGui::TableSetupColumn("r_f");
			ImGui::TableSetupColumn("Evaluations");
			ImGui::TableHeadersRow();
			
			for (const auto& row : m_IntegratorEvaluationRowsRk4)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::TextUnformatted("Rk4");
				ImGui::TableNextColumn(); ImGui::Text("%d", row.stepCount);
				ImGui::TableNextColumn(); showIntegratorFailure(row.failureDistance, row.minFailureDistance);
				ImGui::TableNextColumn(); ImGui::Text("%llu", static_cast<unsigned long long>(row.evaluationCount));

			}

			for (const auto& row : m_IntegratorEvaluationRowsEuler)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::TextUnformatted("Euler");
				ImGui::TableNextColumn(); ImGui::Text("%d", row.stepCount);
				ImGui::TableNextColumn(); showIntegratorFailure(row.failureDistance, row.minFailureDistance);
				ImGui::TableNextColumn(); ImGui::Text("%llu", static_cast<unsigned long long>(row.evaluationCount));
			}
			ImGui::EndTable();
		}
	}

	ImGui::End();
}

gravity::SimulationHUDImGui6::SimulationHUDImGui6(GravitySimulationApp* app)
	:m_App{ app }
{
}

void gravity::SimulationHUDImGui6::RenderImGui()
{
	if (!m_App)
		return;

	ImGui::Begin("(H3) Search Startegy test: Bisection vs Uniform");

	// -----------------------------------------------------------------
	// Visualization toggles
	// -----------------------------------------------------------------
	ImGui::Spacing();
	ImGui::TextUnformatted("Does the bisection search find the failure distance with fewer simulated trajectories compared to a uniform sweep?");
	ImGui::Separator();

	ImGui::InputDouble("mu", &m_TestMu, 0.0, 0.0, "%.4f");
	ImGui::InputDouble("tolerance", &m_TestTolerance, 0.0, 0.0, "%.4f");
	ImGui::InputInt("steps", &m_TestStepCount, 0, 0);


	// Only on the button press
	if (ImGui::Button("Run test") && m_TestMu > 0.0)
	{
		m_BisectionRows = RunSearchStrategyTest(m_TestMu, m_TestTProp, m_TestTolerance, integrators::Integrator::Rk4, m_TestStepCount,
			search::SearchStrategy::Bisection, m_RelativeResolutionChecks);
		m_UniformBelowRows = RunSearchStrategyTest(m_TestMu, m_TestTProp, m_TestTolerance, integrators::Integrator::Rk4, m_TestStepCount,
			search::SearchStrategy::UniformFromBelow, m_RelativeResolutionChecks);
		m_UniformAboveRows = RunSearchStrategyTest(m_TestMu, m_TestTProp, m_TestTolerance, integrators::Integrator::Rk4, m_TestStepCount,
			search::SearchStrategy::UniformFromAbove, m_RelativeResolutionChecks);
	}

	if (!m_BisectionRows.empty() && !m_UniformBelowRows.empty() && !m_UniformAboveRows.empty())
	{

		if (ImGui::BeginTable("integratorEvaluations", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			ImGui::TableSetupColumn("Search");
			ImGui::TableSetupColumn("Resolution");
			ImGui::TableSetupColumn("Trajectories");
			ImGui::TableSetupColumn("Derivatives");
			ImGui::TableHeadersRow();

			for (const auto& row : m_BisectionRows)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::TextUnformatted("Bisection");
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.relativeResolution);
				ImGui::TableNextColumn(); ImGui::Text("%llu", static_cast<unsigned long long>(row.searchTrajectories));
				ImGui::TableNextColumn(); ImGui::Text("%llu", static_cast<unsigned long long>(row.searchDerivatives));

			}

			for (const auto& row : m_UniformBelowRows)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::TextUnformatted("Uniform Below");
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.relativeResolution);
				ImGui::TableNextColumn(); ImGui::Text("%llu", static_cast<unsigned long long>(row.searchTrajectories));
				ImGui::TableNextColumn(); ImGui::Text("%llu", static_cast<unsigned long long>(row.searchDerivatives));

			}

			for (const auto& row : m_UniformAboveRows)
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn(); ImGui::TextUnformatted("Uniform Above");
				ImGui::TableNextColumn(); ImGui::Text("%.2e", row.relativeResolution);
				ImGui::TableNextColumn(); ImGui::Text("%llu", static_cast<unsigned long long>(row.searchTrajectories));
				ImGui::TableNextColumn(); ImGui::Text("%llu", static_cast<unsigned long long>(row.searchDerivatives));

			}
			ImGui::EndTable();
		}
	}

	ImGui::End();
}
