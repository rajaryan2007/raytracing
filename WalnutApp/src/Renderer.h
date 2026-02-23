#pragma once
#include "Walnut/Image.h"
#include <memory>
#include "defines.h"
#include "glm/glm.hpp"
#include "Ray.h"

class Camera;
class Renderer {
public:
	Renderer() = default;

	void OnResize(uint32_t width, uint32_t height);
	void Render(const Camera& camera);

	std::shared_ptr<Walnut::Image> GetFinalImage() const { return m_FinalImage; }
private:
	glm::vec4 TraceRay(const Ray& ray);

	std::shared_ptr<Walnut::Image> m_FinalImage;
	u32* m_ImageData = nullptr;

};