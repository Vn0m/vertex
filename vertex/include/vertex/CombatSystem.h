#pragma once

namespace vertex {

class Registry;

int resolveHits(Registry& registry);

void updateLifetimes(Registry& registry, float deltaTime);

}
