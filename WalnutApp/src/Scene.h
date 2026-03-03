#pragma once 

#include <glm/glm.hpp>
#include <vector>
#include  "defines.h"

struct Material
{
	glm::vec3 albedo = glm::vec3(1.0f);
	f32 roughness{};
	f32 metallic{};

	glm::vec3 emissionColor = glm::vec3(0.0f);
	f32 emissionStrength = 0.0f;

	glm::vec3 GetEmission() const { return emissionColor; }
};

struct Shpere
{
	glm::vec3 position;
	float Radius = 0.0f;

	i32 MaterialIndex{};
};

struct Scene
{
	std::vector<Shpere> Sphere;
	std::vector<Material> Materials;
};