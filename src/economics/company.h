#pragma once

#include "../core/ecs.h"
#include "../core/math.h"
#include <chrono>
#include <vector>
#include <string>

// Forward declarations
namespace RocketLander {
    struct RocketComponent;
}

namespace RocketLander {

enum class ContractType {
    SatelliteDeployment,
    CargoDelivery,
    CrewTransport,
    ResearchMission,
    EmergencyRescue
};

enum class MissionResult {
    Pending,
    Success,
    PartialSuccess,
    Failure,
    Aborted
};

struct Contract {
    uint32_t id;
    ContractType type;
    std::string title;
    std::string description;
    
    // Financial terms
    int64_t basePayment{100000};        // Base payment in credits
    int64_t bonusPayment{25000};        // Bonus for perfect performance
    int64_t penaltyAmount{50000};       // Penalty for failure
    
    // Mission parameters
    float targetPrecision{10.0f};       // Landing precision required (meters)
    float fuelEfficiencyBonus{0.1f};    // Bonus multiplier for fuel efficiency
    std::chrono::seconds timeLimit{600}; // Mission time limit
    
    // Mission state
    MissionResult result{MissionResult::Pending};
    bool isActive{false};
    bool isCompleted{false};
    std::chrono::steady_clock::time_point startTime;
    std::chrono::steady_clock::time_point completionTime;
    
    // Requirements
    float minReputationRequired{0.0f};
    bool requiresCrewCapability{false};
    float minPayloadMass{0.0f};         // kg
    float maxPayloadMass{10000.0f};     // kg
    
    int64_t calculatePayout(float precision, float fuelEfficiency, bool timeBonus) const;
};

struct CompanyFinances : public Component {
    int64_t cashBalance{1000000};        // Starting with 1M credits
    int32_t reputation{100};             // 0-1000 scale
    float insuranceRate{0.05f};          // 5% of mission cost
    
    // Historical data
    uint32_t totalMissions{0};
    uint32_t successfulMissions{0};
    uint32_t failedMissions{0};
    
    // Financial tracking
    int64_t totalRevenue{0};
    int64_t totalExpenses{0};
    int64_t totalInsuranceClaims{0};
    
    std::chrono::steady_clock::time_point foundedDate{std::chrono::steady_clock::now()};
    
    float getSuccessRate() const {
        return totalMissions > 0 ? static_cast<float>(successfulMissions) / totalMissions : 0.0f;
    }
    
    int64_t getNetWorth() const {
        return totalRevenue - totalExpenses;
    }
    
    void updateInsuranceRate() {
        float successRate = getSuccessRate();
        if (successRate > 0.9f) {
            insuranceRate = 0.02f;  // 2% for excellent record
        } else if (successRate > 0.7f) {
            insuranceRate = 0.05f;  // 5% for good record
        } else if (successRate > 0.5f) {
            insuranceRate = 0.10f;  // 10% for poor record
        } else {
            insuranceRate = 0.20f;  // 20% for terrible record
        }
    }
};

struct ResearchData : public Component {
    // Engine technology levels (0-10)
    uint32_t engineEfficiency{1};
    uint32_t thrustToWeight{1};
    uint32_t engineReliability{1};
    
    // Fuel system levels (0-10)
    uint32_t fuelEfficiency{1};
    uint32_t fuelCapacity{1};
    uint32_t fuelTankWeight{1};
    
    // Avionics levels (0-10)
    uint32_t autopilotAccuracy{1};
    uint32_t navigationSystem{1};
    uint32_t landingAssist{1};
    
    // Materials science levels (0-10)
    uint32_t structuralWeight{1};
    uint32_t heatShielding{1};
    uint32_t aerodynamics{1};
    
    // Life support (0-5, unlocks crew missions)
    uint32_t lifeSupportSystem{0};
    
    // Calculate research costs (exponential scaling)
    int64_t getUpgradeCost(const std::string& category, uint32_t currentLevel) const;
    
    // Apply research bonuses to rocket performance
    void applyResearchBonuses(RocketComponent& rocket) const;
    float getFuelEfficiencyMultiplier() const;
    float getThrustMultiplier() const;
    float getStructuralWeightMultiplier() const;
};

struct MarketConditions {
    float fuelPriceMultiplier{1.0f};     // Market fuel price variation
    float demandMultiplier{1.0f};        // Affects contract availability
    float competitionLevel{0.5f};        // 0.0 = no competition, 1.0 = fierce
    
    // Market events
    bool fuelShortage{false};
    bool highDemandPeriod{false};
    bool economicRecession{false};
    
    std::chrono::steady_clock::time_point lastUpdate{std::chrono::steady_clock::now()};
    
    void updateMarketConditions();
    float getContractPaymentMultiplier() const;
};

// Economy management system
class EconomicsSystem {
public:
    EconomicsSystem();
    ~EconomicsSystem();
    
    void initialize(ECS& ecs);
    void update(float deltaTime, ECS& ecs);
    void shutdown();
    
    // Contract management
    std::vector<Contract> generateContracts(const CompanyFinances& finances, const ResearchData& research);
    bool acceptContract(EntityID company, uint32_t contractId);
    void completeContract(EntityID company, uint32_t contractId, const MissionResult& result, 
                         float precision, float fuelEfficiency, bool timeBonus);
    
    // Financial operations
    bool spendMoney(EntityID company, int64_t amount);
    void earnMoney(EntityID company, int64_t amount);
    void payInsurance(EntityID company, int64_t missionCost);
    
    // Research operations
    bool purchaseResearch(EntityID company, const std::string& category);
    void applyResearchToRocket(EntityID rocket, const ResearchData& research);
    
    // Market operations
    int64_t getFuelCost(float fuelMass) const;
    void updateMarket();
    
    const MarketConditions& getMarketConditions() const { return m_market; }
    const std::vector<Contract>& getAvailableContracts() const { return m_availableContracts; }
    const std::vector<Contract>& getActiveContracts() const { return m_activeContracts; }
    
private:
    Contract generateContract(ContractType type, const CompanyFinances& finances, int difficultyLevel) const;
    int32_t calculateReputationChange(const Contract& contract, MissionResult result) const;
    
    std::vector<Contract> m_availableContracts;
    std::vector<Contract> m_activeContracts;
    std::vector<Contract> m_completedContracts;
    
    MarketConditions m_market;
    mutable uint32_t m_nextContractId{1};
    
    // Update timers
    std::chrono::steady_clock::time_point m_lastContractGeneration{std::chrono::steady_clock::now()};
    std::chrono::steady_clock::time_point m_lastMarketUpdate{std::chrono::steady_clock::now()};
    
    // Constants
    static constexpr float CONTRACT_GENERATION_INTERVAL = 30.0f;  // seconds
    static constexpr float MARKET_UPDATE_INTERVAL = 60.0f;        // seconds
    static constexpr int MAX_AVAILABLE_CONTRACTS = 5;
    static constexpr int MAX_ACTIVE_CONTRACTS = 3;
    
    // Base costs and payments
    static constexpr int64_t BASE_FUEL_COST_PER_KG = 2;          // credits per kg
    static constexpr int64_t BASE_CONTRACT_PAYMENT = 50000;       // credits
    static constexpr int64_t RESEARCH_BASE_COST = 25000;         // credits
};

} // namespace RocketLander