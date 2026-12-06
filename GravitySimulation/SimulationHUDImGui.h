#pragma once
#include "ImGuiScene.h"

#include "SimulationConstants.h"
#include "PhysicsHelpers.h"
#include "Tests/ErrorTest.h"
#include "Tests/CheckpointTest.h"
#include "Tests/PrecisionComparisonTest.h"
#include "Tests/StepCountTest.h"
#include "Tests/IntegratorTest.h"

#include <vector>
#include <numbers>
#include <future>

namespace gravity
{
	class GravitySimulationApp;

	class SimulationHUDImGui final : public ge::ImGuiInstance
	{
	public:
		SimulationHUDImGui(GravitySimulationApp* app);
		~SimulationHUDImGui() override = default;

		void UpdateImGui(float) override {}
		void RenderImGui() override;

	private:
		GravitySimulationApp* m_App; // Cached ref

		double m_TestMu{ 1.0 };
		double m_TestRadius{ 1.0 };
		std::vector<ErrorRow> m_DoubleRows;
		std::vector<ErrorRow> m_FloatRows;
	};

	class SimulationHUDImGui2 final : public ge::ImGuiInstance
	{
	public:
		SimulationHUDImGui2(GravitySimulationApp* app);
		~SimulationHUDImGui2() override = default;

		void UpdateImGui(float) override {}
		void RenderImGui() override;

	private:
		GravitySimulationApp* m_App; // Cached ref

		double m_TestMu;
		std::vector<CheckResult> m_CheckpointRows;
	};

	class SimulationHUDImGui3 final : public ge::ImGuiInstance
	{
	public:
		SimulationHUDImGui3(GravitySimulationApp* app);
		~SimulationHUDImGui3() override = default;

		void UpdateImGui(float) override {}
		void RenderImGui() override;

	private:
		GravitySimulationApp* m_App; // Cached ref

		double m_TestMu{ physConstants::MoonMu / (physConstants::EarthMu + physConstants::MoonMu) };
		double m_TestPhase{ 0.0 };
		const double m_TestTProp{ 2 * std::numbers::pi }; // 2*pi -> full revolution, one Earth-Moon period
		int m_TestStepsPerLocal{ 800 };

		std::vector<PrecisionRow> m_PrecisionRows;
	};

	class SimulationHUDImGui4 final : public ge::ImGuiInstance
	{
	public:
		SimulationHUDImGui4(GravitySimulationApp* app);
		~SimulationHUDImGui4() override = default;

		void UpdateImGui(float) override {}
		void RenderImGui() override;

	private:
		GravitySimulationApp* m_App; // Cached ref

		const double m_TestMu{ physConstants::MoonMu / (physConstants::EarthMu + physConstants::MoonMu) };
		const double m_TestTProp{ 2 * std::numbers::pi }; // 2*pi -> full revolution, one Earth-Moon period
		double m_TestTolerance{ 0.01 };

		std::vector<StepToleranceRow> m_StepToleranceRows;
	};

	class SimulationHUDImGui5 final : public ge::ImGuiInstance
	{
	public:
		SimulationHUDImGui5(GravitySimulationApp* app);
		~SimulationHUDImGui5() override = default;

		void UpdateImGui(float) override {}
		void RenderImGui() override;

	private:
		GravitySimulationApp* m_App; // Cached ref

		const double m_TestMu{ physConstants::MoonMu / (physConstants::EarthMu + physConstants::MoonMu) };
		const double m_TestTProp{ 2 * std::numbers::pi }; // 2*pi -> full revolution, one Earth-Moon period
		double m_TestTolerance{ 0.05 };

		std::vector<IntergratorEvaluationRow> m_IntegratorEvaluationRowsRk4;
		std::vector<IntergratorEvaluationRow> m_IntegratorEvaluationRowsEuler;
	};
}