#include "GravitySimulationApp.h"

#include "SceneManager.h"
#include "Scene.h"
#include "GameObject.h"
#include "Components/Transform.h"
#include "Components/TextComponent.h"
#include "Components/CameraZoomComponent.h"
#include "Components/Image.h"

#include "Components/SimulationComponent.h"
#include "Components/CelestialBodyComponent.h"
#include "Components/TrailComponent.h"
#include "Components/HUDUpdatingTextComponent.h"
#include "Components/StarfieldComponent.h"
#include "Components/LagrangePointsComponent.h"

#include "Font.h"
#include "Texture2D.h"
#include "ResourceManager.h"

#include "Renderer.h"
#include "Services/ServiceLocator.h"
#include "Services/InputManager.h"
#include "Commands/ChangeWindowSizeCommand.h"

#include "PhysicsModels.h"
#include "TestHUDImGui.h"
#include "SimulationHUDImGui.h"
#include "PhysicsHelpers.h"
#include "SimulationConstants.h"
#include "Scenario.h"

#include <memory>
#include <utility>
#include <numbers>
#include <string>
#include <sstream>
#include <ios>

void gravity::GravitySimulationApp::Load()
{
	ge::Renderer::GetInstance().SetWindowSize({ 1200, 1200 });

	// Scene setup - a project needs at least one scene to hold its GameObjects
	ge::Scene& scene{ ge::SceneManager::GetInstance().CreateScene("MainScene") };
	ge::SceneManager::GetInstance().SwitchToSceneWithName("MainScene");

	// Starfield Background
	// ------------------------------------------------------------------------------------------------------------
	ge::Texture2D* starfieldTexture{ ge::ResourceManager::GetInstance().LoadTexture("starfieldTiling1.png") };

	auto starfieldObject{ std::make_unique<ge::GameObject>("StarfieldGO") };
	starfieldObject->AddComponent<gravity::StarfieldComponent>(starfieldObject.get(),
		starfieldTexture, 2048.f);

	scene.Add(std::move(starfieldObject));
	// ------------------------------------------------------------------------------------------------------------

	// ------------------------------------------------------------------------------------------------------------
	// Celestial Bodies - Earth and Moon
	// ------------------------------------------------------------------------------------------------------------
	const BodyData earthData{ "Earth", physConstants::EarthMu, physConstants::EarthRadiusKm / physConstants::EarthMoonDistanceKm };
	const BodyData moonData{ "Moon", physConstants::MoonMu, physConstants::MoonRadiusKm / physConstants::EarthMoonDistanceKm };
	const double massRatio{ moonData.mu / (earthData.mu + moonData.mu) };
	
	// Earth - central body
	ge::Texture2D* earthTexture{ ge::ResourceManager::GetInstance().LoadTexture("earth.png") };
	auto earthObject{ std::make_unique<ge::GameObject>("EarthGO") };
	auto* imageCompE{ earthObject->AddComponent<ge::Image>(earthObject.get()) };
	imageCompE->SetTexture(earthTexture);
	imageCompE->SetAnchor({ 0.5f, 0.5f });
	earthObject->GetComponent<ge::Transform>()->SetLocalScale(1.f, 1.f, 1.f);
	
	const State<double> initialEarthState{ { 0.0, 0.0 }, { 0.0, 0.0 } };
	CelestialBodyComponent* earthBodyComp{ earthObject->AddComponent<CelestialBodyComponent>(earthObject.get(), earthData, initialEarthState) };
	earthBodyComp->FitSpriteToRadius(simConstants::BodyDisplayExaggeration, simConstants::MinBodyDiameterWorld);

	scene.Add(std::move(earthObject));

	// Moon - central orbiting body
	ge::Texture2D* moonTexture{ ge::ResourceManager::GetInstance().LoadTexture("Moon.png") };
	auto moonObject{ std::make_unique<ge::GameObject>("MoonGO") };
	auto* imageCompM{ moonObject->AddComponent<ge::Image>(moonObject.get()) };
	imageCompM->SetTexture(moonTexture);
	imageCompM->SetAnchor({ 0.5f, 0.5f });

	const State<double> initialMoonState{ { (1 - massRatio), 0.0}, {0.0, 0.0} };
	CelestialBodyComponent* moonBodyComp{ moonObject->AddComponent<CelestialBodyComponent>(moonObject.get(), moonData, initialMoonState) }; 
	moonBodyComp->FitSpriteToRadius(simConstants::BodyDisplayExaggeration, simConstants::MinBodyDiameterWorld);

	scene.Add(std::move(moonObject));
	// ------------------------------------------------------------------------------------------------------------

	// ------------------------------------------------------------------------------------------------------------
	// Lagrange Points - Earth/Moon
	// ------------------------------------------------------------------------------------------------------------
	auto lagrangePointsObject{ std::make_unique<ge::GameObject>("LagrangePointsGO") };

	auto lagrangePComp{ lagrangePointsObject->AddComponent<LagrangePointsComponent>(
		lagrangePointsObject.get(),
		massRatio,earthBodyComp, moonBodyComp) };

	scene.Add(std::move(lagrangePointsObject));
	// ------------------------------------------------------------------------------------------------------------

	// ------------------------------------------------------------------------------------------------------------
	// Satellites - Orbiting bodies
	// ------------------------------------------------------------------------------------------------------------
	const BodyData satelliteData{ "Satellite", 0.0, 0.0 }; // 0 grav paremeter since it is negligible, radius = 0 -> a point

	// Pcr3bp Satellite
	ge::Texture2D* satelliteTexture{ ge::ResourceManager::GetInstance().LoadTexture("satellite.png") };
	auto satellitePcr3bpObject{ std::make_unique<ge::GameObject>("SatellitePcr3pGO") };
	auto* imageCompSPcr3bp{ satellitePcr3bpObject->AddComponent<ge::Image>(satellitePcr3bpObject.get()) };
	imageCompSPcr3bp->SetTexture(satelliteTexture);
	imageCompSPcr3bp->SetAnchor({ 0.5f, 0.5f });
	satellitePcr3bpObject->GetComponent<ge::Transform>()->SetLocalScale(0.1f, 0.1f, 0.1f);
	auto trailPcr3bp{ satellitePcr3bpObject->AddComponent<TrailComponent>(satellitePcr3bpObject.get(), 5000, 0.02, SDL_Color{ 200, 255, 255, 255 }) };

	const State<double> initialPcr3bpState{ Pcr3bpStart(simConstants::StartingScenario, massRatio) }; // Rotating frame
	auto* bodyCompSPcr3bp{ satellitePcr3bpObject->AddComponent<CelestialBodyComponent>(satellitePcr3bpObject.get(), satelliteData, 
		RotatingToEathCentered(initialPcr3bpState, massRatio, 0.0)) };
	bodyCompSPcr3bp->FitSpriteToRadius(simConstants::BodyDisplayExaggeration, simConstants::MinBodyDiameterWorld);

	ge::Font* fontSat{ ge::ResourceManager::GetInstance().LoadFont("YourFont.otf", 15) };
	auto pcr3bpSatelliteTextGO{ std::make_unique<ge::GameObject>("Prc3bpSatTextGO") };
	pcr3bpSatelliteTextGO->GetComponent<ge::Transform>()->SetLocalPosition({
		satellitePcr3bpObject->GetComponent<ge::Transform>()->GetLocalPosition() + glm::vec3{-400.f, -1300.f, 0.f} });
	pcr3bpSatelliteTextGO->AddComponent<ge::TextComponent>(pcr3bpSatelliteTextGO.get(), "Pcr3bp Satellite", fontSat, SDL_Color{ 200, 255, 255, 255 });
	pcr3bpSatelliteTextGO->SetParent(satellitePcr3bpObject.get(), false);

	scene.Add(std::move(satellitePcr3bpObject));
	scene.Add(std::move(pcr3bpSatelliteTextGO));

	// Two-Body Satellite
	auto satelliteTwoBodyObject{ std::make_unique<ge::GameObject>("SatelliteTwoBodyGO") };
	auto* imageCompSTwoBody{ satelliteTwoBodyObject->AddComponent<ge::Image>(satelliteTwoBodyObject.get()) };
	imageCompSTwoBody->SetTexture(satelliteTexture);
	imageCompSTwoBody->SetAnchor({ 0.5f, 0.5f });
	satelliteTwoBodyObject->GetComponent<ge::Transform>()->SetLocalScale(0.1f, 0.1f, 0.1f);
	auto trailTwoBody{ satelliteTwoBodyObject->AddComponent<TrailComponent>(satelliteTwoBodyObject.get(), 5000, 0.02, SDL_Color{ 255, 127, 0, 255 }) };

	const State<double> initialTwoBodyState{ TwoBodyStart(simConstants::StartingScenario, massRatio) }; // Earth-centred frame
	auto* bodyCompSTwoBody{ satelliteTwoBodyObject->AddComponent<CelestialBodyComponent>(satelliteTwoBodyObject.get(), satelliteData, 
		initialTwoBodyState) };
	bodyCompSTwoBody->FitSpriteToRadius(simConstants::BodyDisplayExaggeration, simConstants::MinBodyDiameterWorld);

	auto twoBodySatelliteTextGO{ std::make_unique<ge::GameObject>("TwoBodySatTextGO") };
	twoBodySatelliteTextGO->GetComponent<ge::Transform>()->SetLocalPosition({
		satelliteTwoBodyObject->GetComponent<ge::Transform>()->GetLocalPosition() + glm::vec3{-400.f, -1300.f, 0.f} });
	twoBodySatelliteTextGO->AddComponent<ge::TextComponent>(twoBodySatelliteTextGO.get(), "TwoBody Satellite", fontSat, SDL_Color{ 255, 127, 0, 255 });
	twoBodySatelliteTextGO->SetParent(satelliteTwoBodyObject.get(), false);

	scene.Add(std::move(satelliteTwoBodyObject));
	scene.Add(std::move(twoBodySatelliteTextGO));
	// ------------------------------------------------------------------------------------------------------------

	// ------------------------------------------------------------------------------------------------------------
	// Simulation GO
	// ------------------------------------------------------------------------------------------------------------
	auto simultionObject{ std::make_unique<ge::GameObject>("SimulationGO") };
	auto* simComp{ simultionObject->AddComponent<SimulationComponent>(simultionObject.get(), massRatio, 
		simConstants::StartingScenario,
		earthBodyComp, moonBodyComp,
		bodyCompSPcr3bp, bodyCompSTwoBody,
		simConstants::StepsPerPrimaryPeriod) };

	scene.Add(std::move(simultionObject));

	simComp->AddVisualizationObserver(trailPcr3bp);
	simComp->AddVisualizationObserver(trailTwoBody);
	simComp->AddVisualizationObserver(lagrangePComp);
	// ------------------------------------------------------------------------------------------------------------

	// HUD
	// ------------------------------------------------------------------------------------------------------------
	CreateHUDObjects(scene, simComp);
	// ------------------------------------------------------------------------------------------------------------


	// 3. Default Camera Setup
	SetupDefaultCamera(scene);

	// 4. ImGui control panel.
	scene.AddImGuiScene(std::make_unique<SimulationHUDImGui>(this, simComp));

	scene.AddImGuiScene(std::make_unique<TestHUDImGui>(this));
	//scene.AddImGuiScene(std::make_unique<TestHUDImGui2>(this));
	scene.AddImGuiScene(std::make_unique<TestHUDImGui3>(this));
	scene.AddImGuiScene(std::make_unique<TestHUDImGui4>(this));
	scene.AddImGuiScene(std::make_unique<TestHUDImGui5>(this));
	scene.AddImGuiScene(std::make_unique<TestHUDImGui6>(this));

	// 5. Bind commands
	BindInputCommands();
}

void gravity::GravitySimulationApp::Update(float)
{
}

void gravity::GravitySimulationApp::FixedUpdate(float)
{
}

void gravity::GravitySimulationApp::BindInputCommands()
{
	auto& input{ ge::ServiceLocator::GetInputManager() };

	// F1: toggle between current window size and 1200x1200
	input.BindKeyboardCommand(SDL_SCANCODE_F1,
		ge::InputManager::InputTrigger::Up,
		std::make_unique<ge::ChangeWindowSizeCommand>(1200, 1200));
}

void gravity::GravitySimulationApp::CreateHUDObjects(ge::Scene& sc, SimulationComponent* simComp)
{
	ge::Font* font{ ge::ResourceManager::GetInstance().LoadFont("YourFont.otf", 24) };

	constexpr glm::vec3 offset{ 0.f, 35.f, 0.f };

	auto jacobiConstantGO{ std::make_unique<ge::GameObject>("Jacobi0GO") };
	jacobiConstantGO->AddComponent<ge::TextComponent>(jacobiConstantGO.get(), "", font);
	jacobiConstantGO->AddComponent<HUDUpdatingComponent>(jacobiConstantGO.get(), 
		[simComp]() -> std::string {
			std::ostringstream ss;
			ss << std::fixed << std::setprecision(6) << simComp->GetJacobiConstant();
			return ss.str(); },
		"Jacobi0: ", "");
	jacobiConstantGO->SetIgnoreCamera(true);
	
	auto jacobiDriftGO{ std::make_unique<ge::GameObject>("JacobiDriftGOGO") };
	jacobiDriftGO->GetComponent<ge::Transform>()->SetLocalPosition(jacobiConstantGO->GetComponent<ge::Transform>()->GetLocalPosition() + offset);
	jacobiDriftGO->AddComponent<ge::TextComponent>(jacobiDriftGO.get(), "", font);
	jacobiDriftGO->AddComponent<HUDUpdatingComponent>(jacobiDriftGO.get(), 
		[simComp]() -> std::string {
			std::ostringstream ss;
			ss << std::scientific << std::setprecision(2) << simComp->GetJacobiDrift();
			return ss.str(); },
		"Jacobi Drift: ", "");
	jacobiDriftGO->SetIgnoreCamera(true);

	auto energyConstantGO{ std::make_unique<ge::GameObject>("Energy0GO") };
	energyConstantGO->GetComponent<ge::Transform>()->SetLocalPosition(jacobiDriftGO->GetComponent<ge::Transform>()->GetLocalPosition() + 
		offset * glm::vec3{ 0, 2, 0 });
	energyConstantGO->AddComponent<ge::TextComponent>(energyConstantGO.get(), "", font);
	energyConstantGO->AddComponent<HUDUpdatingComponent>(energyConstantGO.get(), 
		[simComp]() -> std::string {
			std::ostringstream ss;
			ss << std::fixed << std::setprecision(6) << simComp->GetEnergy();
			return ss.str(); },
		"Energy0: ", "");
	energyConstantGO->SetIgnoreCamera(true);

	auto energyDriftGO{ std::make_unique<ge::GameObject>("EnergyDriftGO") };
	energyDriftGO->GetComponent<ge::Transform>()->SetLocalPosition(energyConstantGO->GetComponent<ge::Transform>()->GetLocalPosition() + offset);
	energyDriftGO->AddComponent<ge::TextComponent>(energyDriftGO.get(), "", font);
	energyDriftGO->AddComponent<HUDUpdatingComponent>(energyDriftGO.get(), 
		[simComp]() -> std::string {
			std::ostringstream ss;
			ss << std::scientific << std::setprecision(2) << simComp->GetEnergyDrift();
			return ss.str(); },
		"Energy Drift: ", "");
	energyDriftGO->SetIgnoreCamera(true);
	
	sc.Add(std::move(jacobiConstantGO));
	sc.Add(std::move(jacobiDriftGO));
	sc.Add(std::move(energyConstantGO));
	sc.Add(std::move(energyDriftGO));

	auto simTimeGO{ std::make_unique<ge::GameObject>("SimTimeGO") };
	simTimeGO->GetComponent<ge::Transform>()->SetLocalPosition(0.f, 400.f, 0.f);
	simTimeGO->AddComponent<ge::TextComponent>(simTimeGO.get(), "", font);
	simTimeGO->AddComponent<HUDUpdatingComponent>(simTimeGO.get(),
		[simComp]() -> std::string {
			std::ostringstream ss;
			ss << std::fixed << simComp->GetSimulationTime();
			return ss.str(); },
		"Sim Time: ", "");
	simTimeGO->SetIgnoreCamera(true);

	sc.Add(std::move(simTimeGO));

	auto deviationGO{ std::make_unique<ge::GameObject>("DeviationGO") };
	deviationGO->GetComponent<ge::Transform>()->SetLocalPosition(400.f, 0.f, 0.f);
	deviationGO->AddComponent<ge::TextComponent>(deviationGO.get(), "", font);
	deviationGO->AddComponent<HUDUpdatingComponent>(deviationGO.get(),
		[simComp]() -> std::string {
			std::ostringstream ss;
			ss << std::scientific << std::setprecision(2) << simComp->GetCurrentDeviation();
			return ss.str(); },
		"Deviation: ", "");
	deviationGO->SetIgnoreCamera(true);

	auto maxDeviationGO{ std::make_unique<ge::GameObject>("MaxDeviationGO") };
	maxDeviationGO->GetComponent<ge::Transform>()->SetLocalPosition(deviationGO->GetComponent<ge::Transform>()->GetLocalPosition() + offset);
	maxDeviationGO->AddComponent<ge::TextComponent>(maxDeviationGO.get(), "", font);
	maxDeviationGO->AddComponent<HUDUpdatingComponent>(maxDeviationGO.get(),
		[simComp]() -> std::string {
			std::ostringstream ss;
			ss << std::scientific << std::setprecision(2) << simComp->GetMaxDeviation();
			return ss.str(); },
		"Max Deviation: ", "");
	maxDeviationGO->SetIgnoreCamera(true);

	sc.Add(std::move(deviationGO));
	sc.Add(std::move(maxDeviationGO));
}

void gravity::GravitySimulationApp::SetupDefaultCamera(ge::Scene& scene)
{
	m_DefaultCamera = std::make_unique<ge::Camera>(glm::vec2{
		static_cast<float>(ge::Renderer::GetInstance().GetWindowDesignSize().first),
		static_cast<float>(ge::Renderer::GetInstance().GetWindowDesignSize().second) });
	m_DefaultCamera->SetPosition({ 0.f, 0.f });

	m_DefaultCamera->SetZoom(0.2f);

	ge::Renderer::GetInstance().SetActiveCamera(m_DefaultCamera.get());

	auto cameraGO{ std::make_unique<ge::GameObject>("GO_Camera") };
	cameraGO->AddComponent<ge::CameraZoomComponent>(cameraGO.get(), m_DefaultCamera.get(), 1.1f);

	scene.Add(std::move(cameraGO));
}
