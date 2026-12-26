#pragma once
#include "physics/PhysicsWorld.h"
struct SceneLight { float x,y,z,radius,power; };
inline constexpr SceneLight kSceneLights[] = {{0,3,0,10,2}};
inline void LoadTestCollision(eage::physics::IPhysicsWorld& world) {
    world.AddStaticBox({0,-0.1f,0},{6,0.1f,6});
    world.AddStaticBox({0,0.5f,1},{0.5f,0.5f,0.5f});
}
