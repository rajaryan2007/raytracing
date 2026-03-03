#include "Walnut/Application.h"
#include "Walnut/EntryPoint.h"

#include "Walnut/Image.h"
#include "Walnut/Random.h"
#include "Walnut/Timer.h"
#include "Renderer.h"
#include "Camera.h"
#include "Scene.h"
#include "glm/gtc/type_ptr.hpp"


using namespace Walnut;

class ExampleLayer : public Walnut::Layer
{
public:
	ExampleLayer()
		:m_Camera(45.0f, 0.1f, 100.0f)
	{
		/*m_Scene.Sphere.push_back(Sphere{ {0.0f,0.0f,0.0f},0.5f,{1.0f,0.0f,1.0f} });*/

		Material& pink = m_Scene.Materials.emplace_back();
		pink.albedo = { 1.0f,0.0f,1.0f };
		pink.roughness = 0.0f;

		Material& blue = m_Scene.Materials.emplace_back();
		 blue.albedo = { 0.2f,0.3f,1.0f };
		 blue.roughness = 0.1f;


		 Material& orange = m_Scene.Materials.emplace_back();
		 orange.albedo = { 0.8f,0.5f,0.2f };
		 orange.roughness = 0.1f;
		 orange.metallic = 1.0f;
		 orange.emissionColor = orange.albedo;
		 orange.emissionStrength = 2.0f;
		{
			Shpere sphere;
			sphere.position = { 0.0f,0.0f,0.0f };
			
			sphere.MaterialIndex = 0;
			sphere.Radius = 1.0f;

			m_Scene.Sphere.push_back(sphere);
		}
		{
			Shpere sphere;

			sphere.position = { -2.0f,0.0f,0.0f };

			sphere.Radius = 1.0f;
			sphere.MaterialIndex = 2;
			m_Scene.Sphere.push_back(sphere);

		}
		{
			Shpere sphere;

			sphere.position = { 0.0f,101.0f,-5.0f };
		
			sphere.Radius = 100.5f;
			sphere.MaterialIndex = 1;
			m_Scene.Sphere.push_back(sphere);

		}
	
	};

	virtual void OnUpdate(float ts) override
	{
		if(m_Camera.OnUpdate(ts))
		{
			m_Renderer.ResetFrameIndex();
		}
	}
	
	virtual void OnUIRender() override
	{
		ImGui::Begin("Hello");
		ImGui::Text(("Last render: %.3fms"), m_LastRenderTime);
		if (ImGui::Button("render"))
		{
			Render();
		};

		ImGui::Checkbox("accumulate", &m_Renderer.GetSettings().Accumulate);
		if(ImGui::Button("reset"))
		{
			m_Renderer.ResetFrameIndex();
		}

		ImGui::End();
		
		ImGui::Begin("scene");
		for(size_t i = 0; i < m_Scene.Sphere.size();i++)
		{
			ImGui::PushID((int)i);
			ImGui::DragFloat3("Position", glm::value_ptr(m_Scene.Sphere[i].position),0.1f);
			ImGui::DragFloat("Radius", &m_Scene.Sphere[i].Radius,0.1f);
			ImGui::DragInt("Material Index", &m_Scene.Sphere[i].MaterialIndex, 1.0f);
			

			ImGui::Separator();

			ImGui::PopID();
		}
		
		for(size_t i = 0; i < m_Scene.Materials.size();i++)
		{
			ImGui::PushID((int)i);
			ImGui::ColorEdit3("Albedo", glm::value_ptr(m_Scene.Materials[i].albedo));
			ImGui::DragFloat("Roughness", &m_Scene.Materials[i].roughness);
			ImGui::DragFloat("Metallic", &m_Scene.Materials[i].metallic);
			ImGui::ColorEdit3("Emission", glm::value_ptr(m_Scene.Materials[i].emissionColor));
			ImGui::DragFloat("Emission Strength", &m_Scene.Materials[i].emissionStrength,0.05f,0.0f,FLT_MAX);
            
            
			ImGui::Separator();
			
			ImGui::PopID();
		}

		ImGui::End();


		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::Begin("Viewport");
        
		m_ViewportWidth = ImGui::GetContentRegionAvail().x;
		m_ViewportHeight = ImGui::GetContentRegionAvail().y;
		auto image = m_Renderer.GetFinalImage();

		if(image)
		   ImGui::Image(image->GetDescriptorSet(), { (float)image->GetWidth(),(float)image->GetHeight() }
		   ,ImVec2(1,0),ImVec2(0,1));
		
		ImGui::End();
		ImGui::PopStyleVar();
		//ImGui::ShowDemoWindow();
		Render();
	}

	void Render()
	{
		Timer timer;

		m_Renderer.OnResize(m_ViewportWidth, m_ViewportHeight);
		m_Camera.OnResize(m_ViewportWidth, m_ViewportHeight);
		m_Renderer.Render(m_Scene,m_Camera);

		m_LastRenderTime = timer.ElapsedMillis();
	}

private:
	Renderer m_Renderer;
	Camera m_Camera{ 45.0f, 0.1f, 100.0f };
	Scene m_Scene;
	std::shared_ptr<Image> m_Image;
	uint32_t *m_ImageData = nullptr;
	uint32_t m_ViewportWidth = 0, m_ViewportHeight = 0;
	float m_LastRenderTime;
};

Walnut::Application* Walnut::CreateApplication(int argc, char** argv)
{
	Walnut::ApplicationSpecification spec;
	spec.Name = "Walnut Example";

	Walnut::Application* app = new Walnut::Application(spec);
	app->PushLayer<ExampleLayer>();
	app->SetMenubarCallback([app]()
	{
		if (ImGui::BeginMenu("File"))
		{
			if (ImGui::MenuItem("Exit"))
			{
				app->Close();
			}
			ImGui::EndMenu();
		}
	});
	return app;
}