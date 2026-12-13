#pragma once

#include <array>
#include <cstddef>

class Random;

class Noise {
public:
    virtual ~Noise() = default;
};

std::array<double, 2> vector_xy(Random& rand);
std::array<double, 3> vector_xyz(Random& rand);
std::array<size_t, 512> permutations(Random& rand);