#pragma once
#include "catalog.h"
#include <string>
#include "core.h"

// Model motor = badan (rigid) + dua roda (diputar sendiri) + cahaya underglow (aditif)
struct BikeModel {
    Mesh body, wheel[2], glow;       // wheel[0] = belakang, wheel[1] = depan (koordinat lokal sumbu roda)
    float wz[2] = {-1, 1}, wr[2] = {.36f, .36f};
};
BikeModel buildBike(const BikeCfg& cfg, int base, bool sport, bool rider, uint32_t shirt, uint32_t helm);

// Mobil sipil / mobil polisi (roda menyatu pada bodi, tidak berputar)
struct CarModel { Mesh body, lightR, lightB; };
CarModel buildCar(uint32_t color, bool cop);
// Bitmap piksel stiker: baris string '#'/'.'
std::vector<std::string> stickerRows(int design);
