#include "render_backend.h"

#include <cassert>
#include <iostream>

int main() {
    NwrasRenderBackendRegistry registry;

    const auto* preview = registry.Find("legacy-opengl-preview");
    assert(preview != nullptr);
    assert(preview->available);

    const auto* horde = registry.Find("horde3d");
    assert(horde != nullptr);
    assert(!horde->available);
    assert(horde->role == "Viewport");
    assert(!registry.SetViewportBackend("horde3d"));
    assert(registry.ViewportBackend() == "legacy-opengl-preview");

    const auto* filament = registry.Find("filament");
    assert(filament != nullptr);
    assert(!filament->available);

    const auto* cycles = registry.Find("cycles");
    assert(cycles != nullptr);
    assert(!cycles->available);

    std::cout << "Render backend registry tests passed.\n";
    return 0;
}
