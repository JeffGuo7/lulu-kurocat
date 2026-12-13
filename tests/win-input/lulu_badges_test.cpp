#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include "../../windows/src/CatPhysics.hpp"

int main() {
    CatSettings settings;
    CatPhysics p;
    assert(settings.showKeyBadges);
    p.triggerKeyDown(PhysicalKey::A,settings);
    assert(p.floatingKeycaps.size()==1 && p.floatingKeycaps.back().label==L"A");
    p.triggerKeyDown(PhysicalKey::Space,settings);
    assert(p.floatingKeycaps.size()==2 && p.floatingKeycaps.back().label==L"Space");
    p.setPasswordFieldFocused(true);
    p.triggerKeyDown(PhysicalKey::F,settings);
    assert(p.floatingKeycaps.empty() && p.keyGlow.empty());
    p.setPasswordFieldFocused(false);
    settings.showKeyBadges=false;
    p.triggerKeyDown(PhysicalKey::J,settings);
    assert(p.floatingKeycaps.empty() && !p.keyGlow.empty());
    std::puts("Lulu badge, suppression and visibility checks passed");
}
