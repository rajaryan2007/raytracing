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

void Renderer::Render(const Scene& scene, const Camera& camera)
{
	if (!m_FinalImage)
		return;

	uint32_t width = m_FinalImage->GetWidth();
	uint32_t height = m_FinalImage->GetHeight();

	m_ActiveScene = &scene;
	m_ActiveCamera = &camera;

	const std::vector<glm::vec3>& rayDirections = camera.GetRayDirections();

	for (uint32_t y = 0; y < height; y++)
	{
		for (uint32_t x = 0; x < width; x++)
		{
			uint32_t index = x + y * width;

			Ray ray;
			ray.Origin = camera.GetPosition();
			ray.Direction = rayDirections[index];

			glm::vec4 color = PerPixel(x, y);

			m_ImageData[index] = Utils::ConvertRGBA(color);
		}
	}

	m_FinalImage->SetData(m_ImageData);
}

glm::vec4 Renderer::PerPixel(u32 x, u32 y)
{
	u32 width = m_FinalImage->GetWidth();
	Ray ray;
	ray.Origin = m_ActiveCamera->GetPosition();
	ray.Direction = m_ActiveCamera->GetRayDirections()[x + y * width];

	glm::vec3 color(0.0f);
	f32 multiplier = 1.0f;
	i32 bounces = 2;
	for (i32 i = 0; i < bounces; i++)
	{
		Renderer::hitPayload payload = TraceRay(ray);

		if (payload.HitDistance < 0.0f) {
			glm::vec3 skyColor = glm::vec3(0.2, 0.4, 0.6) * multiplier;
			color += skyColor * multiplier;
			
			break;
		}
			


		glm::vec3 lightDir = glm::normalize(glm::vec3(-1.0f, -1.0f, -1.0f));
		float lightIntensity = glm::max(glm::dot(payload.WorldNormal, -lightDir), 0.0f);

		const Shpere& sphere = m_ActiveScene->Sphere[payload.ObjectIndex];
		glm::vec3 sphereColor = sphere.albedo * lightIntensity;

		color += sphereColor * multiplier;

		multiplier *= 0.7f;

		ray.Origin = payload.WorldPosition + payload.WorldNormal * 0.001f;
		ray.Direction = glm::reflect(ray.Direction, payload.WorldNormal) + Walnut::Random::InUnitSphere() * 0.1f;
	}



	return glm::vec4(color, 1.0f);
}

Renderer::hitPayload Renderer::TraceRay(const Ray& ray)
{
	i32 closestSphere = -1;
	float hitDistance = std::numeric_limits<float>::max();
	for (size_t i = 0; i < m_ActiveScene->Sphere.size(); i++)
	{

		const Shpere& sphere = m_ActiveScene->Sphere[i];
		glm::vec3 origin = ray.Origin - sphere.position;

		float radius = sphere.Radius;

		float a = glm::dot(ray.Direction, ray.Direction);
		float b = 2.0f * glm::dot(origin, ray.Direction);
		float c = glm::dot(origin, origin) - radius * radius;

		float discriminant = b * b - 4.0f * a * c;

		if (discriminant < 0.0f)
			continue;

		float t = (-b - glm::sqrt(discriminant)) / (2.0f * a);

		if (t > 0.0f && t < hitDistance)
		{
			hitDistance = t;
			closestSphere = (i32)i;
		}

	}
	if (closestSphere < 0)
		return Miss(ray);

	return ClosesHit(ray, hitDistance, closestSphere);

}

Renderer::hitPayload Renderer::ClosesHit(const Ray& ray, f32 hitDistance, i32 objectIndex)
{

	Renderer::hitPayload payload;
	payload.HitDistance = hitDistance;
	payload.ObjectIndex = objectIndex;

	const Shpere* closestSphere = &m_ActiveScene->Sphere[objectIndex];

	glm::vec3 origin = ray.Origin - closestSphere->position;



	payload.WorldPosition = ray.Origin + ray.Direction * hitDistance;
	payload.WorldNormal = glm::normalize(payload.WorldPosition - closestSphere->position);

	return payload;

}

Renderer::hitPayload Renderer::Miss(const Ray& ray)
{
	Renderer::hitPayload payload;
	payload.HitDistance = -1.0f;
	payload.ObjectIndex = -1;
	return payload;

}

void Renderer::OnResize(u32 width, u32 height)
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