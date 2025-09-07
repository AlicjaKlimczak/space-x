#include "company.h"
#include "../physics/physics_system.h"  // For RocketComponent
#include <random>
#include <algorithm>
#include <format>
#include <iostream>

namespace RocketLander {

// Contract implementation
int64_t Contract::calculatePayout(float precision, float fuelEfficiency, bool timeBonus) const {
    int64_t payout = basePayment;
    
    // Precision bonus/penalty
    if (precision <= targetPrecision) {
        float precisionBonus = 1.0f - (precision / targetPrecision);
        payout += static_cast<int64_t>(bonusPayment * precisionBonus);
    } else {
        // Apply penalty for poor precision
        float precisionPenalty = (precision - targetPrecision) / targetPrecision;
        payout -= static_cast<int64_t>(penaltyAmount * std::min(precisionPenalty, 1.0f));
    }
    
    // Fuel efficiency bonus
    if (fuelEfficiency > 1.0f) {
        payout += static_cast<int64_t>(basePayment * fuelEfficiencyBonus * (fuelEfficiency - 1.0f));
    }
    
    // Time bonus
    if (timeBonus) {
        payout += static_cast<int64_t>(basePayment * 0.1f);
    }
    
    return std::max(payout, static_cast<int64_t>(basePayment * 0.1f)); // Minimum 10% of base payment
}

// ResearchData implementation
int64_t ResearchData::getUpgradeCost(const std::string& category, uint32_t currentLevel) const {
    int64_t baseCost = 25000; // Base research cost
    
    // Exponential scaling: cost = base * (1.5^level)
    float multiplier = std::pow(1.5f, static_cast<float>(currentLevel));
    
    // Category-specific cost modifiers
    if (category == "engine" || category == "avionics") {
        multiplier *= 1.2f; // More expensive categories
    } else if (category == "materials") {
        multiplier *= 1.5f; // Most expensive
    } else if (category == "life_support") {
        multiplier *= 2.0f; // Very expensive, unlocks new mission types
    }
    
    return static_cast<int64_t>(baseCost * multiplier);
}

void ResearchData::applyResearchBonuses(RocketComponent& rocket) const {
    // Engine improvements
    rocket.maxThrust *= getThrustMultiplier();
    rocket.specificImpulse += static_cast<float>(engineEfficiency * 2); // +2 Isp per level
    
    // Fuel efficiency
    rocket.fuelConsumptionRate *= getFuelEfficiencyMultiplier();
    
    // Structural weight reduction
    rocket.dryMass *= getStructuralWeightMultiplier();
    
    // Avionics improvements (would affect autopilot, not implemented yet)
    // Navigation and landing assist would improve control accuracy
}

float ResearchData::getFuelEfficiencyMultiplier() const {
    return 1.0f - (static_cast<float>(fuelEfficiency) * 0.05f); // 5% improvement per level
}

float ResearchData::getThrustMultiplier() const {
    return 1.0f + (static_cast<float>(thrustToWeight) * 0.1f); // 10% improvement per level
}

float ResearchData::getStructuralWeightMultiplier() const {
    return 1.0f - (static_cast<float>(structuralWeight) * 0.03f); // 3% weight reduction per level
}

// MarketConditions implementation
void MarketConditions::updateMarketConditions() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_real_distribution<float> dis(0.0f, 1.0f);
    
    auto now = std::chrono::steady_clock::now();
    auto timeSinceUpdate = std::chrono::duration_cast<std::chrono::seconds>(now - lastUpdate).count();
    
    if (timeSinceUpdate < 60) return; // Update every minute
    
    // Random market fluctuations
    fuelPriceMultiplier += (dis(gen) - 0.5f) * 0.1f; // ±5% change
    fuelPriceMultiplier = std::clamp(fuelPriceMultiplier, 0.5f, 2.0f);
    
    demandMultiplier += (dis(gen) - 0.5f) * 0.05f; // ±2.5% change
    demandMultiplier = std::clamp(demandMultiplier, 0.3f, 1.5f);
    
    competitionLevel += (dis(gen) - 0.5f) * 0.02f; // ±1% change
    competitionLevel = std::clamp(competitionLevel, 0.1f, 0.9f);
    
    // Random market events (low probability)
    if (dis(gen) < 0.01f) { // 1% chance
        fuelShortage = !fuelShortage;
        if (fuelShortage) {
            fuelPriceMultiplier *= 1.5f;
            std::cout << "Market Alert: Fuel shortage detected - prices increased!" << std::endl;
        }
    }
    
    if (dis(gen) < 0.005f) { // 0.5% chance
        highDemandPeriod = !highDemandPeriod;
        if (highDemandPeriod) {
            demandMultiplier *= 1.3f;
            std::cout << "Market Alert: High demand period - more contracts available!" << std::endl;
        }
    }
    
    lastUpdate = now;
}

float MarketConditions::getContractPaymentMultiplier() const {
    float multiplier = demandMultiplier;
    
    // Reduce payments based on competition
    multiplier *= (1.0f - competitionLevel * 0.3f); // Up to 30% reduction
    
    // Market events
    if (highDemandPeriod) {
        multiplier *= 1.2f;
    }
    if (economicRecession) {
        multiplier *= 0.7f;
    }
    
    return multiplier;
}

// EconomicsSystem implementation
EconomicsSystem::EconomicsSystem() {
}

EconomicsSystem::~EconomicsSystem() {
    shutdown();
}

void EconomicsSystem::initialize(ECS& ecs) {
    std::cout << "Economics system initialized" << std::endl;
}

void EconomicsSystem::update(float deltaTime, ECS& ecs) {
    auto now = std::chrono::steady_clock::now();
    
    // Update market conditions
    auto marketUpdateTime = std::chrono::duration_cast<std::chrono::seconds>(now - m_lastMarketUpdate).count();
    if (marketUpdateTime >= MARKET_UPDATE_INTERVAL) {
        updateMarket();
        m_lastMarketUpdate = now;
    }
    
    // Generate new contracts periodically
    auto contractUpdateTime = std::chrono::duration_cast<std::chrono::seconds>(now - m_lastContractGeneration).count();
    if (contractUpdateTime >= CONTRACT_GENERATION_INTERVAL && m_availableContracts.size() < MAX_AVAILABLE_CONTRACTS) {
        // TODO: Get player company finances and generate contracts
        // This would require proper entity iteration in ECS
        std::cout << "Generating new contracts..." << std::endl;
        m_lastContractGeneration = now;
    }
}

void EconomicsSystem::shutdown() {
    m_availableContracts.clear();
    m_activeContracts.clear();
    m_completedContracts.clear();
    std::cout << "Economics system shutdown" << std::endl;
}

std::vector<Contract> EconomicsSystem::generateContracts(const CompanyFinances& finances, const ResearchData& research) {
    std::vector<Contract> contracts;
    
    // Generate 2-3 contracts of varying difficulty
    std::vector<ContractType> contractTypes = {
        ContractType::SatelliteDeployment,
        ContractType::CargoDelivery,
        ContractType::ResearchMission
    };
    
    // Add crew transport if life support is researched
    if (research.lifeSupportSystem > 0) {
        contractTypes.push_back(ContractType::CrewTransport);
    }
    
    // Generate contracts based on company reputation
    int numContracts = std::min(3, static_cast<int>(finances.reputation / 100) + 1);
    
    for (int i = 0; i < numContracts; ++i) {
        ContractType type = contractTypes[i % contractTypes.size()];
        int difficultyLevel = (finances.reputation / 200) + 1; // 1-5 difficulty based on reputation
        contracts.push_back(generateContract(type, finances, difficultyLevel));
    }
    
    return contracts;
}

bool EconomicsSystem::acceptContract(EntityID company, uint32_t contractId) {
    auto it = std::find_if(m_availableContracts.begin(), m_availableContracts.end(),
                          [contractId](const Contract& c) { return c.id == contractId; });
    
    if (it != m_availableContracts.end() && m_activeContracts.size() < MAX_ACTIVE_CONTRACTS) {
        it->isActive = true;
        it->startTime = std::chrono::steady_clock::now();
        m_activeContracts.push_back(*it);
        m_availableContracts.erase(it);
        
        std::cout << std::format("Contract {} accepted: {}", contractId, it->title) << std::endl;
        return true;
    }
    
    return false;
}

void EconomicsSystem::completeContract(EntityID company, uint32_t contractId, const MissionResult& result, 
                                      float precision, float fuelEfficiency, bool timeBonus) {
    auto it = std::find_if(m_activeContracts.begin(), m_activeContracts.end(),
                          [contractId](const Contract& c) { return c.id == contractId; });
    
    if (it != m_activeContracts.end()) {
        it->result = result;
        it->isCompleted = true;
        it->completionTime = std::chrono::steady_clock::now();
        
        int64_t payout = 0;
        if (result == MissionResult::Success || result == MissionResult::PartialSuccess) {
            payout = it->calculatePayout(precision, fuelEfficiency, timeBonus);
            earnMoney(company, payout);
        } else if (result == MissionResult::Failure) {
            // Apply penalty
            spendMoney(company, it->penaltyAmount);
        }
        
        m_completedContracts.push_back(*it);
        m_activeContracts.erase(it);
        
        std::cout << std::format("Contract {} completed with result: {}, payout: {}", 
                                contractId, static_cast<int>(result), payout) << std::endl;
    }
}

bool EconomicsSystem::spendMoney(EntityID company, int64_t amount) {
    // TODO: Get CompanyFinances component and update balance
    // This would require proper ECS integration
    std::cout << std::format("Company spending: {} credits", amount) << std::endl;
    return true; // Placeholder
}

void EconomicsSystem::earnMoney(EntityID company, int64_t amount) {
    // TODO: Get CompanyFinances component and update balance
    std::cout << std::format("Company earned: {} credits", amount) << std::endl;
}

void EconomicsSystem::payInsurance(EntityID company, int64_t missionCost) {
    // TODO: Calculate and deduct insurance cost
    std::cout << std::format("Insurance payment: {} credits", static_cast<int64_t>(missionCost * 0.05f)) << std::endl;
}

bool EconomicsSystem::purchaseResearch(EntityID company, const std::string& category) {
    // TODO: Implement research purchase logic
    std::cout << std::format("Research purchased: {}", category) << std::endl;
    return true;
}

void EconomicsSystem::applyResearchToRocket(EntityID rocket, const ResearchData& research) {
    // TODO: Get RocketComponent and apply research bonuses
    std::cout << "Applied research bonuses to rocket" << std::endl;
}

int64_t EconomicsSystem::getFuelCost(float fuelMass) const {
    int64_t baseCost = static_cast<int64_t>(fuelMass * BASE_FUEL_COST_PER_KG);
    return static_cast<int64_t>(baseCost * m_market.fuelPriceMultiplier);
}

void EconomicsSystem::updateMarket() {
    m_market.updateMarketConditions();
    std::cout << std::format("Market update - Fuel price: {:.2f}x, Demand: {:.2f}x, Competition: {:.2f}",
                            m_market.fuelPriceMultiplier, m_market.demandMultiplier, m_market.competitionLevel) << std::endl;
}

Contract EconomicsSystem::generateContract(ContractType type, const CompanyFinances& finances, int difficultyLevel) const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<int64_t> paymentDist(50000, 200000);
    static std::uniform_real_distribution<float> precisionDist(5.0f, 50.0f);
    
    Contract contract;
    contract.id = m_nextContractId++;
    contract.type = type;
    
    // Base payment adjusted for difficulty and market conditions
    contract.basePayment = paymentDist(gen) * difficultyLevel * m_market.getContractPaymentMultiplier();
    contract.bonusPayment = contract.basePayment / 4;
    contract.penaltyAmount = contract.basePayment / 2;
    
    // Mission parameters based on type and difficulty
    contract.targetPrecision = precisionDist(gen) / difficultyLevel; // Higher difficulty = tighter precision
    contract.minReputationRequired = difficultyLevel * 50; // Higher difficulty requires better reputation
    
    switch (type) {
        case ContractType::SatelliteDeployment:
            contract.title = "Satellite Deployment Mission";
            contract.description = "Deploy communication satellite to precise orbit";
            contract.maxPayloadMass = 5000.0f;
            break;
            
        case ContractType::CargoDelivery:
            contract.title = "Cargo Delivery Mission";
            contract.description = "Deliver supplies to remote location";
            contract.maxPayloadMass = 15000.0f;
            contract.targetPrecision *= 1.5f; // Less precision required
            break;
            
        case ContractType::CrewTransport:
            contract.title = "Crew Transport Mission";
            contract.description = "Transport crew safely to destination";
            contract.requiresCrewCapability = true;
            contract.basePayment *= 2; // Higher pay for crew missions
            contract.targetPrecision *= 0.5f; // Much higher precision required
            break;
            
        case ContractType::ResearchMission:
            contract.title = "Scientific Research Mission";
            contract.description = "Deploy scientific equipment for research";
            contract.maxPayloadMass = 8000.0f;
            contract.fuelEfficiencyBonus = 0.2f; // Higher efficiency bonus
            break;
            
        case ContractType::EmergencyRescue:
            contract.title = "Emergency Rescue Mission";
            contract.description = "Time-critical rescue operation";
            contract.timeLimit = std::chrono::seconds(300); // 5 minute limit
            contract.basePayment *= 3; // Very high pay
            contract.requiresCrewCapability = true;
            break;
    }
    
    return contract;
}

int32_t EconomicsSystem::calculateReputationChange(const Contract& contract, MissionResult result) const {
    int32_t baseChange = 0;
    
    switch (result) {
        case MissionResult::Success:
            baseChange = 10 + (static_cast<int32_t>(contract.basePayment) / 10000);
            break;
        case MissionResult::PartialSuccess:
            baseChange = 5 + (static_cast<int32_t>(contract.basePayment) / 20000);
            break;
        case MissionResult::Failure:
            baseChange = -(15 + (static_cast<int32_t>(contract.basePayment) / 5000));
            break;
        case MissionResult::Aborted:
            baseChange = -(5 + (static_cast<int32_t>(contract.basePayment) / 15000));
            break;
        default:
            break;
    }
    
    // Crew missions have higher reputation impact
    if (contract.requiresCrewCapability) {
        baseChange = static_cast<int32_t>(baseChange * 1.5f);
    }
    
    return baseChange;
}

} // namespace RocketLander