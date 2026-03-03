#pragma once
#include "Walnut/Image.h"
#include <memory>
#include "defines.h"
#include "glm/glm.hpp"
#include "Ray.h"
#include "Scene.h"


class Camera;
class Renderer {
public:
	struct Settings {
		bool Accumulate = true;
	};


	Renderer() = default;

	void OnResize(uint32_t width, uint32_t height);
	void Render(const Scene& scene,const Camera& camera);

	std::shared_ptr<Walnut::Image> GetFinalImage() const { return m_FinalImage; }

	void ResetFrameIndex() { m_FrameIndex = 1; }
	Settings& GetSettings() { return m_Settings; }

private:
	struct hitPayload
	{
		f32 HitDistance;
		glm::vec3 WorldPosition;
		glm::vec3 WorldNormal;

        i32 ObjectIndex;
	};

	glm::vec4 PerPixel(u32 x,u32 y);
	hitPayload TraceRay(const Ray& ray);
	hitPayload ClosesHit(const Ray& ray,f32 hitDistance,i32 objectIndex);
	hitPayload Miss(const Ray& ray);

	Settings m_Settings;

	std::vector<u32> m_ImageHorizontalIter, m_ImageVerticalIter;

	const Scene* m_ActiveScene = nullptr;
	const Camera* m_ActiveCamera = nullptr;
	std::shared_ptr<Walnut::Image> m_FinalImage;
	u32* m_ImageData = nullptr;
	glm::vec4* m_AccumulationData = nullptr;


	u32 m_FrameIndex = 1;
};