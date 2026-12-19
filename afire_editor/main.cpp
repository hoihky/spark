#include "afire/editor/EditorGame.hpp"
#include "afire/engine/Engine.hpp"
#include "afire/engine/EngineRunOptions.hpp"

#include <exception>
#include <iostream>
#include <print>

int main() {
    try {
        Afire::Engine engine(Afire::NewEditorGame());
        engine.Run(Afire::EngineRunOptions{});
    } catch (const std::exception& e) {
        std::println(std::cerr, "AfireEditor: {}", e.what());
        return 1;
    }
    return 0;
}
