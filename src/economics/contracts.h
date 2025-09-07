#pragma once

#include "company.h"
#include "../core/math.h"
#include "../game/game_state.h"
#include <vector>
#include <memory>

namespace RocketLander {

struct LandingTarget {
    Math::Vec2 position{0.0f, 0.0f};        // Landing pad center position
    float radius{10.0f};                    // Landing pad radius (meters)
    float precisionBonus{1.0f};             // Multiplier for precision landing
    bool isActive{false};                   // Whether this target is currently active
    std::string name{"Landing Pad"};        // Target identifier
};

struct Mission {
    Contract contract;                      // Associated contract
    LandingTarget target;                   // Landing target
    EntityID assignedRocket{INVALID_ENTITY}; // Rocket assigned to this mission
    
    // Mission state
    bool isStarted{false};
    bool isCompleted{false};
    std::chrono::steady_clock::time_point missionStartTime;
    
    // Performance tracking
    float bestPrecision{1000.0f};           // Best landing precision achieved (meters)
    float fuelUsed{0.0f};                   // Fuel consumed during mission (kg)
    float initialFuel{0.0f};                // Starting fuel amount (kg)
    bool missionTimeExpired{false};         // Whether mission timed out
    
    // Landing criteria
    float landingVelocity{0.0f};            // Landing velocity (m/s)
    bool successfulLanding{false};          // Whether rocket landed safely
    bool crashLanding{false};               // Whether rocket crashed
    
    float getFuelEfficiency() const {
        return initialFuel > 0.0f ? (1.0f - (fuelUsed / initialFuel)) : 0.0f;
    }
    
    bool isTimeBonus() const {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>
            (std::chrono::steady_clock::now() - missionStartTime);
        return elapsed < (contract.timeLimit / 2); // Completed in under half the time limit
    }
    
    MissionResult evaluateResult() const;
};

// Contract and mission management system
class ContractsSystem {
public:
    ContractsSystem();
    ~ContractsSystem();
    
    void initialize(ECS& ecs);
    void update(float deltaTime, ECS& ecs, const EconomicsSystem& economics);
    void shutdown();
    
    // Contract management
    void generateNewContracts(EntityID playerCompany, ECS& ecs, const EconomicsSystem& economics);
    bool acceptContract(EntityID playerCompany, uint32_t contractId, ECS& ecs);
    void startMission(uint32_t contractId, EntityID rocket);
    void completeMission(uint32_t contractId, ECS& ecs, EconomicsSystem& economics);
    
    // Mission state management
    void updateActiveMissions(float deltaTime, ECS& ecs);
    void checkLandingConditions(EntityID rocket, ECS& ecs);
    
    // Landing target management
    void createLandingTarget(const Math::Vec2& position, float radius, const std::string& name);
    void createLandingTargetEntity(ECS& ecs, const Math::Vec2& position, float radius, const std::string& name);
    const LandingTarget* getActiveLandingTarget() const;
    
    // Mission queries
    const std::vector<Contract>& getAvailableContracts() const { return m_availableContracts; }
    const std::vector<Mission>& getActiveMissions() const { return m_activeMissions; }
    const std::vector<Mission>& getCompletedMissions() const { return m_completedMissions; }
    
    Mission* findActiveMission(EntityID rocket);
    Mission* findMissionByContract(uint32_t contractId);
    
    // UI support
    std::string getContractDescription(const Contract& contract) const;
    std::string getMissionStatus(const Mission& mission) const;
    
    // Landing detection parameters (public for access by Mission)
    static constexpr float MAX_SAFE_LANDING_VELOCITY = 5.0f;     // m/s
    static constexpr float MAX_CRASH_LANDING_VELOCITY = 15.0f;   // m/s
    static constexpr float LANDING_DETECTION_HEIGHT = 2.0f;     // meters above ground
    
private:
    void evaluateMissionPerformance(Mission& mission, EntityID rocket, ECS& ecs);
    void updateMissionTimer(Mission& mission, float deltaTime);
    LandingTarget generateLandingTarget(ContractType type, PlanetType planet, int difficulty) const;
    
    std::vector<Contract> m_availableContracts;
    std::vector<Mission> m_activeMissions;
    std::vector<Mission> m_completedMissions;
    std::vector<LandingTarget> m_landingTargets;
    
    // Generation parameters
    std::chrono::steady_clock::time_point m_lastContractGeneration{std::chrono::steady_clock::now()};
    static constexpr float CONTRACT_GENERATION_INTERVAL = 45.0f;  // seconds
    static constexpr int MAX_AVAILABLE_CONTRACTS = 4;
    static constexpr int MAX_ACTIVE_MISSIONS = 2;
    
};

// Contract generation utilities
namespace ContractGenerator {
    Contract generateSatelliteDeployment(int difficulty, const MarketConditions& market);
    Contract generateCargoDelivery(int difficulty, const MarketConditions& market);
    Contract generateCrewTransport(int difficulty, const MarketConditions& market);
    Contract generateResearchMission(int difficulty, const MarketConditions& market);
    Contract generateEmergencyRescue(int difficulty, const MarketConditions& market);
    
    LandingTarget createPrecisionTarget(const Math::Vec2& position, float difficulty);
    LandingTarget createCargoTarget(const Math::Vec2& position, float difficulty);
    LandingTarget createCrewTarget(const Math::Vec2& position, float difficulty);
    
    std::string generateContractTitle(ContractType type, const std::string& locationName);
    std::string generateContractDescription(ContractType type, const Contract& contract);
}

} // namespace RocketLander