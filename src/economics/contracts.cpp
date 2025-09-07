#include "contracts.h"
#include "../rendering/basic_renderer.h"
#include <random>
#include <algorithm>
#include <format>
#include <iostream>

namespace RocketLander {

// Mission implementation
MissionResult Mission::evaluateResult() const {
    if (!isCompleted) return MissionResult::Pending;
    
    if (crashLanding || missionTimeExpired) {
        return MissionResult::Failure;
    }
    
    if (!successfulLanding) {
        return MissionResult::Aborted;
    }
    
    // Check if mission meets success criteria
    if (bestPrecision <= contract.targetPrecision) {
        // Perfect or near-perfect landing
        if (bestPrecision <= contract.targetPrecision * 0.5f && 
            landingVelocity <= ContractsSystem::MAX_SAFE_LANDING_VELOCITY * 0.5f) {
            return MissionResult::Success;
        }
        return MissionResult::Success;
    } else if (bestPrecision <= contract.targetPrecision * 2.0f) {
        // Acceptable but not ideal landing
        return MissionResult::PartialSuccess;
    }
    
    return MissionResult::Failure;
}

// ContractsSystem implementation
ContractsSystem::ContractsSystem() {
}

ContractsSystem::~ContractsSystem() {
    shutdown();
}

void ContractsSystem::initialize(ECS& ecs) {
    // Create initial landing targets as actual ECS entities
    createLandingTargetEntity(ecs, {0.0f, 5.0f}, 15.0f, "Primary Landing Pad");
    createLandingTargetEntity(ecs, {200.0f, 10.0f}, 10.0f, "Precision Landing Zone");
    createLandingTargetEntity(ecs, {-150.0f, 8.0f}, 20.0f, "Cargo Delivery Platform");
    
    std::cout << "Contracts system initialized with " << m_landingTargets.size() << " landing targets" << std::endl;
}

void ContractsSystem::update(float deltaTime, ECS& ecs, const EconomicsSystem& economics) {
    // Update active missions
    updateActiveMissions(deltaTime, ecs);
    
    // Generate new contracts periodically
    auto now = std::chrono::steady_clock::now();
    auto timeSinceLastGeneration = std::chrono::duration_cast<std::chrono::seconds>(
        now - m_lastContractGeneration).count();
    
    if (timeSinceLastGeneration >= CONTRACT_GENERATION_INTERVAL && 
        m_availableContracts.size() < MAX_AVAILABLE_CONTRACTS) {
        
        // Find player company (assume entity ID 1 for now)
        generateNewContracts(1, ecs, economics);
        m_lastContractGeneration = now;
    }
}

void ContractsSystem::shutdown() {
    m_availableContracts.clear();
    m_activeMissions.clear();
    m_completedMissions.clear();
    m_landingTargets.clear();
    std::cout << "Contracts system shutdown" << std::endl;
}

void ContractsSystem::generateNewContracts(EntityID playerCompany, ECS& ecs, const EconomicsSystem& economics) {
    if (!ecs.hasComponent<CompanyFinances>(playerCompany)) {
        std::cout << "Warning: Player company does not have finances component" << std::endl;
        return;
    }
    
    const auto& finances = ecs.getComponent<CompanyFinances>(playerCompany);
    const auto& research = ecs.hasComponent<ResearchData>(playerCompany) ? 
                          ecs.getComponent<ResearchData>(playerCompany) : ResearchData{};
    
    const auto& market = economics.getMarketConditions();
    
    // Generate 1-2 new contracts based on reputation
    int numContracts = (finances.reputation >= 200) ? 2 : 1;
    int difficulty = std::min(5, std::max(1, finances.reputation / 100));
    
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<int> contractTypeDis(0, 2); // 0-2 for basic contracts
    
    for (int i = 0; i < numContracts; ++i) {
        ContractType type = static_cast<ContractType>(contractTypeDis(gen));
        
        // Add crew transport if life support is available
        if (research.lifeSupportSystem > 0 && finances.reputation >= 300) {
            static std::uniform_int_distribution<int> advancedTypeDis(0, 3);
            int typeChoice = advancedTypeDis(gen);
            if (typeChoice == 3) type = ContractType::CrewTransport;
        }
        
        Contract contract;
        switch (type) {
            case ContractType::SatelliteDeployment:
                contract = ContractGenerator::generateSatelliteDeployment(difficulty, market);
                break;
            case ContractType::CargoDelivery:
                contract = ContractGenerator::generateCargoDelivery(difficulty, market);
                break;
            case ContractType::CrewTransport:
                contract = ContractGenerator::generateCrewTransport(difficulty, market);
                break;
            default:
                contract = ContractGenerator::generateResearchMission(difficulty, market);
                break;
        }
        
        m_availableContracts.push_back(contract);
    }
    
    std::cout << std::format("Generated {} new contracts (difficulty level {})", numContracts, difficulty) << std::endl;
}

bool ContractsSystem::acceptContract(EntityID playerCompany, uint32_t contractId, ECS& ecs) {
    auto contractIt = std::find_if(m_availableContracts.begin(), m_availableContracts.end(),
                                  [contractId](const Contract& c) { return c.id == contractId; });
    
    if (contractIt == m_availableContracts.end() || m_activeMissions.size() >= MAX_ACTIVE_MISSIONS) {
        return false;
    }
    
    // Check if player meets reputation requirements
    if (ecs.hasComponent<CompanyFinances>(playerCompany)) {
        const auto& finances = ecs.getComponent<CompanyFinances>(playerCompany);
        if (finances.reputation < contractIt->minReputationRequired) {
            std::cout << std::format("Contract {} requires {} reputation, player has {}", 
                                    contractId, contractIt->minReputationRequired, finances.reputation) << std::endl;
            return false;
        }
    }
    
    // Create mission from contract
    Mission mission;
    mission.contract = *contractIt;
    mission.target = generateLandingTarget(contractIt->type, PlanetType::Earth, 1); // TODO: Use actual planet
    mission.isStarted = false;
    
    m_activeMissions.push_back(mission);
    m_availableContracts.erase(contractIt);
    
    std::cout << std::format("Accepted contract {}: {}", contractId, mission.contract.title) << std::endl;
    return true;
}

void ContractsSystem::startMission(uint32_t contractId, EntityID rocket) {
    Mission* mission = findMissionByContract(contractId);
    if (!mission || mission->isStarted) return;
    
    mission->isStarted = true;
    mission->assignedRocket = rocket;
    mission->missionStartTime = std::chrono::steady_clock::now();
    
    // Activate landing target
    mission->target.isActive = true;
    
    std::cout << std::format("Started mission for contract {}: {}", contractId, mission->contract.title) << std::endl;
}

void ContractsSystem::completeMission(uint32_t contractId, ECS& ecs, EconomicsSystem& economics) {
    Mission* mission = findMissionByContract(contractId);
    if (!mission || mission->isCompleted) return;
    
    mission->isCompleted = true;
    mission->target.isActive = false;
    
    MissionResult result = mission->evaluateResult();
    float fuelEfficiency = mission->getFuelEfficiency();
    bool timeBonus = mission->isTimeBonus();
    
    // Complete the contract in the economics system
    economics.completeContract(1, contractId, result, mission->bestPrecision, fuelEfficiency, timeBonus);
    
    // Move to completed missions
    m_completedMissions.push_back(*mission);
    
    // Remove from active missions
    auto it = std::find_if(m_activeMissions.begin(), m_activeMissions.end(),
                          [contractId](const Mission& m) { return m.contract.id == contractId; });
    if (it != m_activeMissions.end()) {
        m_activeMissions.erase(it);
    }
    
    std::cout << std::format("Completed mission for contract {}: Result = {}", 
                            contractId, static_cast<int>(result)) << std::endl;
}

void ContractsSystem::updateActiveMissions(float deltaTime, ECS& ecs) {
    for (auto& mission : m_activeMissions) {
        if (!mission.isStarted) continue;
        
        updateMissionTimer(mission, deltaTime);
        
        if (mission.assignedRocket != INVALID_ENTITY) {
            checkLandingConditions(mission.assignedRocket, ecs);
            evaluateMissionPerformance(mission, mission.assignedRocket, ecs);
        }
    }
}

void ContractsSystem::checkLandingConditions(EntityID rocket, ECS& ecs) {
    if (!ecs.hasComponent<Transform>(rocket) || !ecs.hasComponent<RigidBody>(rocket)) {
        return;
    }
    
    const auto& transform = ecs.getComponent<Transform>(rocket);
    const auto& rigidBody = ecs.getComponent<RigidBody>(rocket);
    
    // Check if rocket is near ground level
    if (transform.position.y <= LANDING_DETECTION_HEIGHT) {
        Mission* mission = findActiveMission(rocket);
        if (!mission) return;
        
        // Calculate landing velocity and precision
        float velocity = 0.0f; // TODO: Calculate actual velocity from physics body
        float distanceToTarget = glm::length(transform.position - mission->target.position);
        
        mission->landingVelocity = velocity;
        mission->bestPrecision = std::min(mission->bestPrecision, distanceToTarget);
        
        // Determine landing result
        if (velocity <= MAX_SAFE_LANDING_VELOCITY) {
            mission->successfulLanding = true;
            std::cout << std::format("Successful landing! Precision: {:.2f}m, Velocity: {:.2f}m/s", 
                                    distanceToTarget, velocity) << std::endl;
        } else if (velocity <= MAX_CRASH_LANDING_VELOCITY) {
            mission->successfulLanding = true; // Rough but survivable
            std::cout << std::format("Rough landing! Precision: {:.2f}m, Velocity: {:.2f}m/s", 
                                    distanceToTarget, velocity) << std::endl;
        } else {
            mission->crashLanding = true;
            std::cout << std::format("Crash landing! Velocity: {:.2f}m/s too high", velocity) << std::endl;
        }
    }
}

void ContractsSystem::createLandingTarget(const Math::Vec2& position, float radius, const std::string& name) {
    LandingTarget target;
    target.position = position;
    target.radius = radius;
    target.name = name;
    target.isActive = false;
    
    m_landingTargets.push_back(target);
}

void ContractsSystem::createLandingTargetEntity(ECS& ecs, const Math::Vec2& position, float radius, const std::string& name) {
    // Create both the LandingTarget struct (for contracts) and ECS entity (for rendering)
    createLandingTarget(position, radius, name);
    
    // Create ECS entity with Transform and VisualLandingPad components
    EntityID padEntity = ecs.createEntity();
    
    // Add Transform component for positioning
    Transform transform;
    transform.position = position;
    transform.rotation = 0.0f;
    ecs.addComponent(padEntity, transform);
    
    // Add VisualLandingPad component for rendering  
    VisualLandingPad visual;
    visual.platform.size = Math::Vec2(radius * 2.2f, radius * 0.5f);
    visual.outerRing.radius = radius;
    visual.innerRing.radius = radius * 0.6f;
    visual.isActive = false;
    visual.pulsePhase = 0.0f;
    ecs.addComponent(padEntity, visual);
    
    std::cout << std::format("Created landing pad entity {} at ({:.1f}, {:.1f}) with radius {:.1f}", 
                            padEntity, position.x, position.y, radius) << std::endl;
}

const LandingTarget* ContractsSystem::getActiveLandingTarget() const {
    for (const auto& target : m_landingTargets) {
        if (target.isActive) {
            return &target;
        }
    }
    return nullptr;
}

Mission* ContractsSystem::findActiveMission(EntityID rocket) {
    auto it = std::find_if(m_activeMissions.begin(), m_activeMissions.end(),
                          [rocket](const Mission& m) { return m.assignedRocket == rocket; });
    return (it != m_activeMissions.end()) ? &(*it) : nullptr;
}

Mission* ContractsSystem::findMissionByContract(uint32_t contractId) {
    auto it = std::find_if(m_activeMissions.begin(), m_activeMissions.end(),
                          [contractId](const Mission& m) { return m.contract.id == contractId; });
    return (it != m_activeMissions.end()) ? &(*it) : nullptr;
}

void ContractsSystem::evaluateMissionPerformance(Mission& mission, EntityID rocket, ECS& ecs) {
    if (!ecs.hasComponent<RocketComponent>(rocket)) return;
    
    const auto& rocketComp = ecs.getComponent<RocketComponent>(rocket);
    
    // Track fuel usage
    if (mission.initialFuel == 0.0f) {
        mission.initialFuel = rocketComp.currentFuelMass;
    }
    mission.fuelUsed = mission.initialFuel - rocketComp.currentFuelMass;
}

void ContractsSystem::updateMissionTimer(Mission& mission, float deltaTime) {
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>
        (std::chrono::steady_clock::now() - mission.missionStartTime);
    
    if (elapsed > mission.contract.timeLimit) {
        mission.missionTimeExpired = true;
        std::cout << std::format("Mission {} timed out after {} seconds", 
                                mission.contract.id, elapsed.count()) << std::endl;
    }
}

LandingTarget ContractsSystem::generateLandingTarget(ContractType type, PlanetType planet, int difficulty) const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> positionDis(-300.0f, 300.0f);
    static std::uniform_real_distribution<float> elevationDis(0.0f, 20.0f);
    
    LandingTarget target;
    target.position = {positionDis(gen), elevationDis(gen)};
    target.isActive = false;
    
    switch (type) {
        case ContractType::SatelliteDeployment:
            target = ContractGenerator::createPrecisionTarget(target.position, difficulty);
            break;
        case ContractType::CargoDelivery:
            target = ContractGenerator::createCargoTarget(target.position, difficulty);
            break;
        case ContractType::CrewTransport:
            target = ContractGenerator::createCrewTarget(target.position, difficulty);
            break;
        default:
            target.radius = 15.0f / difficulty; // Smaller radius for higher difficulty
            target.name = "Research Landing Zone";
            break;
    }
    
    return target;
}

// ContractGenerator implementation
namespace ContractGenerator {

Contract generateSatelliteDeployment(int difficulty, const MarketConditions& market) {
    static uint32_t contractIdCounter = 1000;
    
    Contract contract;
    contract.id = contractIdCounter++;
    contract.type = ContractType::SatelliteDeployment;
    contract.title = generateContractTitle(ContractType::SatelliteDeployment, "Orbit");
    contract.basePayment = static_cast<int64_t>(75000 * difficulty * market.getContractPaymentMultiplier());
    contract.bonusPayment = contract.basePayment / 3;
    contract.penaltyAmount = contract.basePayment / 2;
    contract.targetPrecision = 20.0f / difficulty;
    contract.maxPayloadMass = 5000.0f;
    contract.minReputationRequired = difficulty * 25;
    contract.description = generateContractDescription(ContractType::SatelliteDeployment, contract);
    
    return contract;
}

Contract generateCargoDelivery(int difficulty, const MarketConditions& market) {
    static uint32_t contractIdCounter = 2000;
    
    Contract contract;
    contract.id = contractIdCounter++;
    contract.type = ContractType::CargoDelivery;
    contract.title = generateContractTitle(ContractType::CargoDelivery, "Station Alpha");
    contract.basePayment = static_cast<int64_t>(60000 * difficulty * market.getContractPaymentMultiplier());
    contract.bonusPayment = contract.basePayment / 4;
    contract.penaltyAmount = contract.basePayment / 3;
    contract.targetPrecision = 30.0f / difficulty;
    contract.maxPayloadMass = 15000.0f;
    contract.minReputationRequired = difficulty * 20;
    contract.description = generateContractDescription(ContractType::CargoDelivery, contract);
    
    return contract;
}

Contract generateCrewTransport(int difficulty, const MarketConditions& market) {
    static uint32_t contractIdCounter = 3000;
    
    Contract contract;
    contract.id = contractIdCounter++;
    contract.type = ContractType::CrewTransport;
    contract.title = generateContractTitle(ContractType::CrewTransport, "Lunar Base");
    contract.basePayment = static_cast<int64_t>(150000 * difficulty * market.getContractPaymentMultiplier());
    contract.bonusPayment = contract.basePayment / 2;
    contract.penaltyAmount = contract.basePayment;
    contract.targetPrecision = 10.0f / difficulty;
    contract.maxPayloadMass = 8000.0f;
    contract.requiresCrewCapability = true;
    contract.minReputationRequired = difficulty * 50;
    contract.description = generateContractDescription(ContractType::CrewTransport, contract);
    
    return contract;
}

Contract generateResearchMission(int difficulty, const MarketConditions& market) {
    static uint32_t contractIdCounter = 4000;
    
    Contract contract;
    contract.id = contractIdCounter++;
    contract.type = ContractType::ResearchMission;
    contract.title = generateContractTitle(ContractType::ResearchMission, "Research Site");
    contract.basePayment = static_cast<int64_t>(85000 * difficulty * market.getContractPaymentMultiplier());
    contract.bonusPayment = contract.basePayment / 2;
    contract.penaltyAmount = contract.basePayment / 3;
    contract.targetPrecision = 25.0f / difficulty;
    contract.maxPayloadMass = 8000.0f;
    contract.fuelEfficiencyBonus = 0.25f;
    contract.minReputationRequired = difficulty * 30;
    contract.description = generateContractDescription(ContractType::ResearchMission, contract);
    
    return contract;
}

Contract generateEmergencyRescue(int difficulty, const MarketConditions& market) {
    static uint32_t contractIdCounter = 5000;
    
    Contract contract;
    contract.id = contractIdCounter++;
    contract.type = ContractType::EmergencyRescue;
    contract.title = "Emergency Rescue Operation";
    contract.basePayment = static_cast<int64_t>(250000 * difficulty * market.getContractPaymentMultiplier());
    contract.bonusPayment = contract.basePayment;
    contract.penaltyAmount = contract.basePayment / 2;
    contract.targetPrecision = 15.0f / difficulty;
    contract.timeLimit = std::chrono::seconds(300); // 5 minutes
    contract.requiresCrewCapability = true;
    contract.minReputationRequired = difficulty * 75;
    contract.description = "Time-critical rescue operation. Lives depend on your success!";
    
    return contract;
}

LandingTarget createPrecisionTarget(const Math::Vec2& position, float difficulty) {
    LandingTarget target;
    target.position = position;
    target.radius = 15.0f / difficulty;
    target.precisionBonus = 1.0f + (difficulty * 0.2f);
    target.name = "Precision Landing Zone";
    return target;
}

LandingTarget createCargoTarget(const Math::Vec2& position, float difficulty) {
    LandingTarget target;
    target.position = position;
    target.radius = 25.0f / difficulty;
    target.precisionBonus = 1.0f + (difficulty * 0.1f);
    target.name = "Cargo Platform";
    return target;
}

LandingTarget createCrewTarget(const Math::Vec2& position, float difficulty) {
    LandingTarget target;
    target.position = position;
    target.radius = 8.0f / difficulty;
    target.precisionBonus = 1.5f + (difficulty * 0.3f);
    target.name = "Crew Landing Pad";
    return target;
}

std::string generateContractTitle(ContractType type, const std::string& locationName) {
    switch (type) {
        case ContractType::SatelliteDeployment:
            return std::format("Deploy Satellite to {}", locationName);
        case ContractType::CargoDelivery:
            return std::format("Cargo Delivery to {}", locationName);
        case ContractType::CrewTransport:
            return std::format("Crew Transport to {}", locationName);
        case ContractType::ResearchMission:
            return std::format("Research Mission at {}", locationName);
        case ContractType::EmergencyRescue:
            return std::format("Emergency Rescue at {}", locationName);
        default:
            return std::format("Mission to {}", locationName);
    }
}

std::string generateContractDescription(ContractType type, const Contract& contract) {
    switch (type) {
        case ContractType::SatelliteDeployment:
            return std::format("Deploy a {} kg satellite with precision landing within {} meters. "
                             "Payment: {} credits.", 
                             contract.maxPayloadMass, contract.targetPrecision, contract.basePayment);
        case ContractType::CargoDelivery:
            return std::format("Deliver {} kg of supplies with landing precision within {} meters. "
                             "Payment: {} credits.",
                             contract.maxPayloadMass, contract.targetPrecision, contract.basePayment);
        case ContractType::CrewTransport:
            return std::format("Transport crew safely with precision landing within {} meters. "
                             "High safety standards required. Payment: {} credits.",
                             contract.targetPrecision, contract.basePayment);
        case ContractType::ResearchMission:
            return std::format("Deploy scientific equipment with {} kg payload capacity. "
                             "Fuel efficiency bonus available. Payment: {} credits.",
                             contract.maxPayloadMass, contract.basePayment);
        default:
            return std::format("Complete mission objective. Payment: {} credits.", contract.basePayment);
    }
}

} // namespace ContractGenerator

} // namespace RocketLander