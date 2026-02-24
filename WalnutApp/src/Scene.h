#pragma once 

#include <glm/glm.hpp>
#include <vector>

struct Shpere
{
	glm::vec3 position;
	float Radius = 0.0f;

	glm::vec3 albedo = glm::vec3(1.0f);
};

struct Scene
{
	std::vector<Shpere> Sphere;
};;