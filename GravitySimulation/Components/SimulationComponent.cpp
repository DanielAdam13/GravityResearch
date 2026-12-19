#include "SimulationComponent.h"
#include "GameObject.h"

#include "Components/CelestialBodyComponent.h"

#include <memory>

gravity::SimulationComponent::SimulationComponent(ge::GameObject* owner, double massRatio,
	CelestialBodyComponent* pcr3bpOrbiter, CelestialBodyComponent* twoBodyOrbiter,
	double timeIntervalH)
	:ge::Component::Component(owner),
	m_Pcr3bpModel{ std::make_unique<Pcr3bp<double>>(massRatio) },
	m_TwoBodyModel{ std::make_unique<TwoBody<double>>(massRatio) },
	m_CachedMu{ m_Pcr3bpModel->GetMu() },
	m_Pcr3bpOrbiter{ pcr3bpOrbiter },
	m_TwoBodyOrbiter{ twoBodyOrbiter },
	m_H{ timeIntervalH },
	m_TimeScale{ m_H * 60 }
{
}

void gravity::SimulationComponent::FixedUpdateComponent(float engineDT)
{
	m_Accumulator += m_TimeScale * static_cast<double>(engineDT); // Simulation units per real second
	uint64_t steps{ 0 };
	while (m_Accumulator >= m_H && steps < m_MaxSubsteps)
	{
		// Progress Pcr3bp model and satellite
		m_Pcr3bpState = m_Pcr3bpModel->Rk4Step(m_Pcr3bpOrbiter->GetCurrentState(), m_H);
		m_Pcr3bpOrbiter->SetState(m_Pcr3bpState);

		// Progress TwoBody model and satellite
		m_TwoBodyState = m_TwoBodyModel->Rk4Step(m_TwoBodyOrbiter->GetCurrentState(), m_H);
		m_TwoBodyOrbiter->SetState(m_TwoBodyState);

		++m_StepCount; // time = count * h
		m_Accumulator -= m_H;
		++steps;
	}

	if (steps == m_MaxSubsteps)
	{
		m_Accumulator = 0.0; // reset accumulator, avoid a runaway loop
	}
}

void gravity::SimulationComponent::ResetModel(std::unique_ptr<BaseModel<double>> model)
{
	m_Pcr3bpModel = std::move(model);
	Reset();
}

void gravity::SimulationComponent::Reset()
{
	//m_Central->Reset();
	m_Pcr3bpOrbiter->Reset();
	m_Accumulator = 0.0;
	m_StepCount = 0;
}

double gravity::SimulationComponent::GetModelConservedQuantity() const
{
	return m_Pcr3bpModel->ConservedQuantity(m_Pcr3bpOrbiter->GetCurrentState());
}

double gravity::SimulationComponent::GetModelCachedMu() const
{
	return m_Pcr3bpModel->GetMu();
}
