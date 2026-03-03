#include "Renderer.h"

#include "Walnut/Random.h"
#include "glm/glm.hpp"
#include "Camera.h"
#include <execution>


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

	static u32 wang_hash(u32 seed)
	{
		seed = (seed ^ 61) ^ (seed >> 16);
		seed *= 9;
		seed = seed ^ (seed >> 4);
		seed *= 0x27d4eb2d;
		seed = seed ^ (seed >> 15);
		return seed;
	}

	static float RandomFloat(u32& seed)
	{
		return (float)wang_hash(seed) / (float)std::numeric_limits<u32>::max();
	}

	static glm::vec3 InUnitSphere(u32& seed)
	{
		float z = RandomFloat(seed) * 2.0f - 1.0f;
		float a = RandomFloat(seed) * 2.0f * 3.1415926f;
		float r = sqrt(1.0f - z * z);
		return glm::vec3(r * cos(a), r * sin(a), z);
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

	/*if(m_Settings.Accumulate)
	{
		for (uint32_t i = 0; i < width * height; i++)
			m_AccumulationData[i] *= (float)m_FrameIndex / (m_FrameIndex + 1);
	}*/

	if(m_FrameIndex == 1)
	{
		for (uint32_t i = 0; i < width * height; i++)
			m_AccumulationData[i] = glm::vec4(0.0f);
	}

	const std::vector<glm::vec3>& rayDirections = camera.GetRayDirections();

	
#define MT
#ifdef MT
 

	std::for_each(std::execution::par,m_ImageVerticalIter.begin(), m_ImageVerticalIter.end(), [this](uint32_t& y) 
		{
			std::for_each(std::execution::par,m_ImageHorizontalIter.begin(), m_ImageHorizontalIter.end(), [this, y](uint32_t& x)
				{
					uint32_t index = x + y * m_FinalImage->GetWidth();
					Ray ray;
					ray.Origin = m_ActiveCamera->GetPosition();
					ray.Direction = m_ActiveCamera->GetRayDirections()[index];
					glm::vec4 color = PerPixel(x, y);
					m_AccumulationData[index] += color;
					glm::vec4 accumulatedColor = m_AccumulationData[index] / (float)m_FrameIndex;
					accumulatedColor = glm::pow(accumulatedColor, glm::vec4(1.0f / 2.2f)); // Gamma correction
					m_ImageData[index] = Utils::ConvertRGBA(accumulatedColor);
			   });
		});
#else
	for (uint32_t y = 0; y < height; y++)
	{
		for (uint32_t x = 0; x < width; x++)
		{
			uint32_t index = x + y * width;

			

			Ray ray;
			ray.Origin = camera.GetPosition();
			ray.Direction = rayDirections[index];

			glm::vec4 color = PerPixel(x, y);

			m_AccumulationData[index] += color;
			glm::vec4 accumulatedColor = m_AccumulationData[index] / (float)m_FrameIndex;

			accumulatedColor = glm::pow(accumulatedColor, glm::vec4(1.0f / 2.2f)); // Gamma correction
			m_ImageData[index] = Utils::ConvertRGBA(accumulatedColor);
		}
	 }
#endif
	m_FinalImage->SetData(m_ImageData);

	if(m_Settings.Accumulate)
		m_FrameIndex++;
	else
	{
		m_FrameIndex = 1;
	}
}

glm::vec4 Renderer::PerPixel(u32 x, u32 y)
{
	u32 width = m_FinalImage->GetWidth();
	Ray ray;
	ray.Origin = m_ActiveCamera->GetPosition();
	ray.Direction = m_ActiveCamera->GetRayDirections()[x + y * width];

	glm::vec3 color(0.0f);
	glm::vec3 Contribution(1.0f);
	u32 seed = x * width + y;
	seed *= m_FrameIndex;

	 constexpr i32 bounces = 5;
	for (i32 i = 0; i < bounces; i++)
	{    
		seed += i;
		Renderer::hitPayload payload = TraceRay(ray);

		if (payload.HitDistance < 0.0f) {
			glm::vec3 skyColor = glm::vec3(0.6, 0.7, 0.9) * Contribution;
			//color += skyColor * Contribution;
			
			break;
		}

		/*glm::vec3 lightDir = glm::normalize(glm::vec3(1.0f, 1.0f, -1.0f));
		float lightIntensity = glm::max(glm::dot(payload.WorldNormal, -lightDir), 0.0f);*/

		const Shpere& sphere = m_ActiveScene->Sphere[payload.ObjectIndex];
		const Material& Materials = m_ActiveScene->Materials[sphere.MaterialIndex];
	/*	glm::vec3 sphereColor = Materials.albedo * lightIntensity;*/

		//color += Materials.albedo * Contribution;

		Contribution *= Materials.albedo;
		color += Materials.GetEmission() ;

		ray.Origin = payload.WorldPosition + payload.WorldNormal * 0.001f;
		/*ray.Direction = glm::reflect(ray.Direction, payload.WorldNormal + Materials.roughness * Walnut::Random::Vec3(-0.5f,0.5f));*/
	    
		ray.Direction = glm::normalize(payload.WorldNormal + Utils::InUnitSphere(seed));
	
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

	delete[] m_AccumulationData;
	m_AccumulationData = new glm::vec4[width * height];

	m_ImageHorizontalIter.resize(width);
	m_ImageVerticalIter.resize(height);

	for (u32 i = 0; i < height; i++)
	{
		m_ImageVerticalIter[i] = i;
	}
	for (u32 i = 0; i < width; i++)
	{
		m_ImageHorizontalIter[i] = i;
	}
}