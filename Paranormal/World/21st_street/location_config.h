#pragma once
#include "../../graphics/math3d.h"

namespace street21 {

struct LocationConfig {
    float worldHalfExtent = 54.0f;

    // Player spawn outside on 21st Street facing North (-Z) toward the expanded house
    Vec3 playerSpawnPos = Vec3(0.0f, 1.7f, 16.5f);
    float playerSpawnYaw = 0.0f;
    float playerSpawnPitch = 0.0f;
    float playerRadius = 0.34f;

    // Main street (East-West along X, centered at Z = +18.2)
    float roadCenterZ = 18.2f;
    float roadWidth = 7.6f;
    float roadLength = 96.0f;
    float roadTopY = 0.0f;

    // Sidewalk & curb (along North side of road at Z = +13.3)
    float sidewalkCenterZ = 13.3f;
    float sidewalkDepth = 2.0f;
    float sidewalkTopY = 0.14f;

    // Driveway on East side connecting street (Z = +14.4) to side utility/garage pad (Z = +7.5)
    float drivewayCenterX = 5.6f;
    float drivewayWidth = 3.2f;
    float drivewayZMin = 7.5f;
    float drivewayZMax = 14.4f;

    float groundY = 0.0f;

    // Expanded 18.0m x 15.0m House Footprint
    float houseMinX = -9.0f;
    float houseMaxX =  9.0f;
    float houseMinZ = -7.5f;
    float houseMaxZ =  7.5f;
    float wallThickness = 0.24f;
    float interiorWallThickness = 0.16f;
    float wallHeight = 3.15f;
    float floorTopY = 0.22f;

    // Covered Front Porch (X: -2.8 to +2.8, Z: +7.5 to +9.5)
    float porchMinX = -2.8f;
    float porchMaxX =  2.8f;
    float porchMinZ =  7.5f;
    float porchMaxZ =  9.5f;
    float porchTopY = 0.24f;

    // Front Entrance Doorway (South wall Z = +7.5, X: -0.65 to +0.65)
    float frontDoorCenterX = 0.0f;
    float frontDoorZ = 7.5f;
    float frontDoorWidth = 1.30f;
    float frontDoorHeight = 2.28f;

    // Paranormal test electromagnetic source inside the Main Hallway / Living transition
    Vec3 emfAnomalyPos = Vec3(-3.8f, 1.2f, 3.6f);

    // Key outdoor light positions
    Vec3 porchLightPos = Vec3(1.45f, 2.45f, 7.75f);
    Vec3 streetLampEastPos = Vec3(9.5f, 3.25f, 13.3f);
    Vec3 streetLampWestPos = Vec3(-9.5f, 3.25f, 13.3f);
};

} // namespace street21
