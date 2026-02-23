#include "Renderer.h"

#include "Walnut/Random.h"
#include "glm/glm.hpp"
#include "Camera.h"

namespace Utils
{
	static uint32_t ConvertRGBA(const glm::vec4& color)
	{
		glm::vec4 clamped = glm::clamp(color, 0.0f, 1.0f);

		uint8_t r = (uint8_t)(clamped.r * 255.0f);
		uint8_t g = (uint8_t)(clamped.g * 255.0f);
		uint8_t b = (uint8_t)(clamped.b * 255.0f);
		uint8_t a = (uint8_t)(clamped.a * 255.0f);

		return (a << 24) | (b << 16) | (g << 8) | r;
	}
}

void Renderer::Render(const Camera& camera)
{
	if (!m_FinalImage)
		return;

	uint32_t width = m_FinalImage->GetWidth();
	uint32_t height = m_FinalImage->GetHeight();

	Ray ray;
	ray.Origin = camera.GetPosition();

	const std::vector<glm::vec3>& rayDirections = camera.GetRayDirections();

	
	for (uint32_t y = 0; y < height; y++)
	{
		for (uint32_t x = 0; x < width; x++)
		{
			uint32_t index = x + y * width;

			ray.Direction = rayDirections[index];

			glm::vec4 color = TraceRay(ray);

			m_ImageData[index] = Utils::ConvertRGBA(color);
		}
	}

	m_FinalImage->SetData(m_ImageData);
}

glm::vec4 Renderer::TraceRay(const Ray& ray)
{
	constexpr float radius = 1.5f;
	const glm::vec3 sphereCenter(0.0f, 0.0f, 0.0f);

	glm::vec3 origin = ray.Origin - sphereCenter;

	float a = glm::dot(ray.Direction, ray.Direction);
	float b = 2.0f * glm::dot(origin, ray.Direction);
	float c = glm::dot(origin, origin) - radius * radius;

	float discriminant = b * b - 4.0f * a * c;

	if (discriminant < 0.0f)
		return glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);

	float t = (-b - glm::sqrt(discriminant)) / (2.0f * a);

	glm::vec3 hitPoint = ray.Origin + ray.Direction * t;
	glm::vec3 normal = glm::normalize(hitPoint - sphereCenter);

	glm::vec3 lightDir = glm::normalize(glm::vec3(1.0f, 1.0f, -1.0f));

	float diffuse = glm::max(glm::dot(normal, -lightDir), 0.0f);

	glm::vec3 sphereColor(1.0f, 0.0f, 1.0f);
	sphereColor *= diffuse;

	return glm::vec4(sphereColor, 1.0f);
}

void Renderer::OnResize(uint32_t width, uint32_t height)
{
	if (m_FinalImage)
	{
		if (m_FinalImage->GetWidth() == width &&
			m_FinalImage->GetHeight() == height)
			return;

		m_FinalImage->Resize(width, height);
	}
	else
	{
		m_FinalImage = std::make_shared<Walnut::Image>(
			width, height, Walnut::ImageFormat::RGBA);
	}

	delete[] m_ImageData;
	m_ImageData = new uint32_t[width * height];
}