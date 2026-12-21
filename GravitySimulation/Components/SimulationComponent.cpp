#include "SimulationComponent.h"
#include "GameObject.h"

#include "Components/CelestialBodyComponent.h"

#include <cmath>

gravity::SimulationComponent::SimulationComponent(ge::GameObject* owner, double massRatio,
	const Scenario& scenario,
	CelestialBodyComponent* earth, CelestialBodyComponent* moon,
	CelestialBodyComponent* pcr3bpOrbiter, CelestialBodyComponent* twoBodyOrbiter,
	uint64_t simulationSteps)
	:ge::Component::Component(owner),
	m_Scenario{ scenario },
	m_Pcr3bpModel{ Pcr3bp<double>(massRatio) },
	m_TwoBodyModel{ TwoBody<double>(1 - massRatio) },
	m_Mu{ m_Pcr3bpModel.GetMu() },
	m_Earth{ earth },
	m_Moon{ moon },
	m_Pcr3bpOrbiter{ pcr3bpOrbiter },
	m_TwoBodyOrbiter{ twoBodyOrbiter },
	m_MaxSubstepsCap{ simulationSteps },
	m_H{ helpers::OrbitPeriod(simConstants::StartingScenario.r0, 1.0 - massRatio) / simConstants::StepsPerPrimaryPeriod }, // Primary Period / SimulationSteps
	m_TimeScale{ 0.5 }
{
	Reset();
}

void gravity::SimulationComponent::FixedUpdateComponent(float engineDT)
{
	m_Accumulator += m_TimeScale * static_cast<double>(engineDT); // Simulation units per real second
	uint64_t steps{ 0 };

	while (m_Accumulator >= m_H && steps < m_MaxSubstepsCap)
	{
		// Progress models steps from Integration State
		// ------------
		m_Pcr3bpState = m_Pcr3bpModel.Rk4Step(m_Pcr3bpState, m_H);

		m_TwoBodyState = m_TwoBodyModel.Rk4Step(m_TwoBodyState, m_H);
		// ------------

		++m_StepCount; // time = count * h
		m_SimulationTime = m_StepCount * m_H;
		m_Accumulator -= m_H;
		++steps;

		// Deviation calculation
		// ------------
		const auto pcrSatelliteEarthInertial{ RotatingToEathCentered(m_Pcr3bpState, m_Mu, GetSimulationTime()) };
		m_CurrentDeviation = glm::length(pcrSatelliteEarthInertial.position - m_TwoBodyState.position) / m_Scenario.r0;
		m_MaxDeviation = std::max(m_MaxDeviation, m_CurrentDeviation);
		// ------------
	}
	
	// Reached limit
	if (steps == m_MaxSubstepsCap)
	{
		m_Accumulator = 0.0; // reset accumulator, avoid a runaway loop
	}

	UpdateCelestialBodyStates();
}

void gravity::SimulationComponent::Reset()
{
	m_Accumulator = 0.0;
	m_StepCount = 0;
	m_SimulationTime = 0.0; 
	m_CurrentDeviation = m_MaxDeviation = 0.0;

	// Rotating frame
	m_Pcr3bpState = Pcr3bpStart(m_Scenario, m_Mu);
	// Earth-centred frame
	m_TwoBodyState = TwoBodyStart(m_Scenario, m_Mu);

	m_JacobiConstant0 = m_Pcr3bpModel.ConservedQuantity(m_Pcr3bpState);
	m_TwoBodyEnergy0 = m_TwoBodyModel.ConservedQuantity(m_TwoBodyState);

	// Clear trails
	m_Pcr3bpOrbiter->Reset();
	m_TwoBodyOrbiter->Reset();

	UpdateCelestialBodyStates();
}

double gravity::SimulationComponent::GetJacobiConstant() const
{
	return  m_Pcr3bpModel.ConservedQuantity(m_Pcr3bpState);
}

double gravity::SimulationComponent::GetJacobiDrift() const
{
	double currentJacobi{ m_Pcr3bpModel.ConservedQuantity(m_Pcr3bpState) };
	return std::abs(currentJacobi - m_JacobiConstant0) / std::abs(m_JacobiConstant0);
}

double gravity::SimulationComponent::GetEnergy() const
{
	return m_TwoBodyModel.ConservedQuantity(m_TwoBodyState);
}

double gravity::SimulationComponent::GetEnergyDrift() const
{
	double currentEnergy{ m_TwoBodyModel.ConservedQuantity(m_TwoBodyState) };
	return std::abs(currentEnergy - m_TwoBodyEnergy0) / std::abs(m_TwoBodyEnergy0);
}

void gravity::SimulationComponent::SetScenario(const Scenario& sc, int stepsPerLocal)
{
	m_Scenario = sc;
	m_H = helpers::OrbitPeriod(sc.r0, 1.0 - m_Mu) / stepsPerLocal;
	m_MaxSubstepsCap = stepsPerLocal;

	Reset();
}

void gravity::SimulationComponent::SetViewFrame(displayFrames::ViewFrame frame)
{
	m_Frame = frame;

	Reset();
}

void gravity::SimulationComponent::SetShowDebug(bool show)
{
	if (m_ShowDebug == show)
		return;

	m_ShowDebug = show;
	m_VisualizationSubject.NotifyObservers(
		static_cast<int>(show ? VisualizationEvent::ShowDebug : VisualizationEvent::HideDebug), 
		nullptr);
}

void gravity::SimulationComponent::UpdateCelestialBodyStates()
{
	// Calculates the CelestialBodies' positions depending on the ViewFrame
	const auto framePositions{ displayFrames::ToViewFrame(m_Frame, m_Mu, GetSimulationTime(), 
		m_Pcr3bpState.position, m_TwoBodyState.position) };

	m_Earth->SetState({ framePositions.earth, {} });
	m_Moon->SetState({ framePositions.moon, {} });

	m_Pcr3bpOrbiter->SetState({ framePositions.pcrSat, {} });
	m_TwoBodyOrbiter->SetState({ framePositions.twoBodySat, {} });
}
