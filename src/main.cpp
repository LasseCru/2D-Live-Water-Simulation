#include "app/App.hpp"

#include <cstdio>
#include <exception>

int main() {
    try {
        App app;
        return app.run();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Fehler: %s\n", e.what());
        return 1;
    }
}
