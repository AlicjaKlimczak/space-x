#include <iostream>
#include <memory>
#include <stdexcept>

// Note: Once C++23 modules are fully supported, these will become:
// import core.engine;
#include "core/engine.h"

int main() {
    try {
        auto engine = std::make_unique<RocketLander::Engine>();
        engine->initialize();
        engine->run();
        engine->shutdown();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return -1;
    }
    
    return 0;
}