#pragma once
#include "Components/Component.h"
#include "PhysicsModels.h"
#include "PhysicsHelpers.h"
#include "Scenario.h"
#include "DisplayFrames.h" // Rendering, depending on View Frame type
#include "SimulationConstants.h"

#include "ObservableSubject.h" // For debug show/hide
#include "Observer.h" // For debug show/hide

#include <cstdint>

namespace ge
{
	class GameObject;
}

namespace gravity
{
	class CelestialBodyComponent;

	/*
	* Progresses the accumulation of the simulation.
	* Creates and Owns the model - TwoBody or PCR3BP.
	*/
	class SimulationComponent final : public ge::Component
	{
	public:
		// ---- TYPE IDENTIFIER ----
		// Every Simulation Component Instance shares the same component type ID
		static constexpr ge::ComponentTypeID StaticTypeID{ 0 };

		SimulationComponent(ge::GameObject* owner, double massRatio, 
			const Scenario& scenario,
			CelestialBodyComponent* earth, CelestialBodyComponent* moon,
			CelestialBodyComponent* pcr3bpOrbiter, CelestialBodyComponent* twoBodyOrbiter,
			uint64_t simulationSteps = 800);

		virtual void UpdateComponent(float) override {}
		// Physics-based time intervals
		virtual void FixedUpdateComponent(float engineDT) override;
		virtual void RenderComponent() const override {}

		void Reset();

		const State<double>& GetPcr3bpState() const { return m_Pcr3bpState; }
		const State<double>& GetTwoBodyState() const { return m_TwoBodyState; }

		double GetSimulationTime() const { return m_SimulationTime; }

		double GetJacobiConstant() const;
		double GetJacobiDrift() const;
		double GetEnergy() const;
		double GetEnergyDrift() const;
		double GetCurrentDeviation() const { return m_CurrentDeviation; }
		double GetMaxDeviation() const { return m_MaxDeviation; }
		double GetMu() const { return m_Mu; }

		double GetTimeScale() const { return m_TimeScale; }
		void SetTimeScale(double scale) { m_TimeScale = scale; }

		Scenario GetScenario() const { return m_Scenario; }
		uint64_t GetStepsPerLocal() const { return m_MaxSubstepsCap; }
		void SetScenario(const Scenario& sc, int stepsPerLocal);

		displayFrames::ViewFrame GetViewFrame() const { return m_Frame; }
		void SetViewFrame(displayFrames::ViewFrame frame);

		// For debug show/hide
		inline void AddVisualizationObserver(ge::IObserver* observer)
		{
			m_VisualizationSubject.AddObserver(observer);
		}
		void SetShowDebug(bool show);
		bool GetShowDebug() const { return m_ShowDebug; }

	private:
		void UpdateCelestialBodyStates();

		// Simulation Setup Data variables
		// ----------------------------------
		displayFrames::ViewFrame m_Frame{ simConstants::CoordinateViewFrame };
		Scenario m_Scenario;

		Pcr3bp<double> m_Pcr3bpModel;
		TwoBody<double> m_TwoBodyModel;

		State<double> m_Pcr3bpState;
		State<double> m_TwoBodyState;

		double m_JacobiConstant0;
		double m_TwoBodyEnergy0;
		double m_CurrentDeviation;
		double m_MaxDeviation;

		const double m_Mu;
		// ----------------------------------

		CelestialBodyComponent* m_Earth;
		CelestialBodyComponent* m_Moon;
		CelestialBodyComponent* m_Pcr3bpOrbiter;
		CelestialBodyComponent* m_TwoBodyOrbiter;

		// Accumulation variables
		// ----------------------------------
		uint64_t m_MaxSubstepsCap;
		double m_H; // Constant time interval, Primary Period / SimulationSteps
		double m_TimeScale; // Smoother frames for visual simulation - How many steps per real second?, only UpdateComponent's position setting
		double m_Accumulator{ 0.0 };
		uint64_t m_StepCount{ 0 };
		double m_SimulationTime{ 0.0 };
		// ----------------------------------

		ge::Subject m_VisualizationSubject;

		bool m_ShowDebug{ true };
	};

	enum class VisualizationEvent
	{
		ShowDebug,
		HideDebug
	};
}