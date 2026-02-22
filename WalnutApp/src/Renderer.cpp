#include "Renderer.h"

#include "Walnut/Random.h"
#include "glm/glm.hpp"
#include <iostream>

void Renderer::Render()
{
	/*if (!m_Image || m_ViewportWidth != m_Image->GetWidth() || m_ViewportHeight != m_Image->GetHeight())
	{
		m_Image = std::make_shared<Image>(m_ViewportWidth, m_ViewportHeight, ImageFormat::RGBA);
		delete[] m_ImageData;
		m_ImageData = new uint32_t[m_ViewportWidth * m_ViewportHeight];
	}*/
	for(u32 y = 0; y < m_FinalImage->GetHeight(); y++)
	{
		for (u32 x = 0; x < m_FinalImage->GetWidth(); x++)
		{
			glm::vec2 coord = { (float)x / m_FinalImage->GetWidth(), (float)y / m_FinalImage->GetHeight() };
			PerPixel(coord);
			m_ImageData[y * m_FinalImage->GetWidth() + x] = PerPixel(coord);	
		}
	}
	std::cout << m_FinalImage->GetWidth()<<":" << m_FinalImage->GetHeight() << "ratio" << std::endl;

	m_FinalImage->SetData(m_ImageData);
}

u32 Renderer::PerPixel(glm::vec2 coord)
{
	f32 pixelX = coord.x * m_FinalImage->GetWidth();
	f32 pixelY = coord.y * m_FinalImage->GetHeight();
	f32 width = (f32)m_FinalImage->GetWidth();
	f32 height = (f32)m_FinalImage->GetHeight();

	f32 aspectRatio = (f32)width / (f32)height;
	 
    f32 x = ((pixelX + 0.5f) / width) * 2.0f - 1.0f;
    f32 y = ((pixelY + 0.5f) / height) * 2.0f - 1.0f;
	 
	f32 nx = (x / aspectRatio + 1.0f) * 0.5f;  // normalize to 0–1
	f32 ny = (y + 1.0f) * 0.5f;                // normalize to 0–1

    x *= aspectRatio;
	u8 r = (u8)(nx * 255.0f);
	u8 g = (u8)(ny * 255.0f);



	glm::vec3 rayDireaction(x, y, -1.0f);
	glm::vec3 rayOrigin(0.0f, 0.0f, 2.0f);
	f32 radius = 0.5f;

	f32 a = glm::dot(rayDireaction, rayDireaction);
	f32 b = 2.0f * glm::dot(rayOrigin, rayDireaction);
	f32 c = glm::dot(rayOrigin, rayOrigin) - radius * radius;


	f32 discriminant = b * b - 4.0f * a * c;
	if(discriminant >= 0.0f)
	{
		return 0xffff00ff;
	}

	return 0xff000000;
}

void Renderer::OnResize(uint32_t width, uint32_t height)
{

	if (m_FinalImage)
	{
		if(m_FinalImage->GetWidth() == width && m_FinalImage->GetHeight() == height)
			return;
		m_FinalImage->Resize(width, height);
	}
	else 
	{
		m_FinalImage = std::make_shared<Walnut::Image>(width, height, Walnut::ImageFormat::RGBA);
	}

	delete[] m_ImageData;
	m_ImageData = new uint32_t[width * height];
}