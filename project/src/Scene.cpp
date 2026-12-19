#include "Scene.h"
#include "Utils.h"
#include "Material.h"

namespace dae {

#pragma region Base Scene
	//Initialize Scene with Default Solid Color Material (RED)
	Scene::Scene() :
		m_Materials({ new Material_SolidColor({1,0,0}) })
	{
		m_SphereGeometries.reserve(32);
		m_PlaneGeometries.reserve(32);
		m_TriangleMeshGeometries.reserve(32);
		m_Lights.reserve(32);
	}

	Scene::~Scene()
	{
		for (auto& pMaterial : m_Materials)
		{
			delete pMaterial;
			pMaterial = nullptr;
		}

		m_Materials.clear();
	}

	void dae::Scene::GetClosestHit(const Ray& ray, HitRecord& closestHit) const
	{
		HitRecord tempHit{};

		for (const auto& plane : m_PlaneGeometries)
		{
			GeometryUtils::HitTest_Plane(plane, ray, tempHit);
			closestHit = (tempHit.t < closestHit.t) ? tempHit : closestHit;
		}

		for (const auto& sphere : m_SphereGeometries)
		{
			GeometryUtils::HitTest_Sphere(sphere, ray, tempHit);
			closestHit = (tempHit.t < closestHit.t) ? tempHit : closestHit;
		}

		for(const auto& triangleMesh : m_TriangleMeshGeometries)
		{
			GeometryUtils::HitTest_TriangleMesh(triangleMesh, ray, tempHit);
			closestHit = (tempHit.t < closestHit.t) ? tempHit : closestHit;
		}
	}

	bool Scene::DoesHit(const Ray& ray) const
	{
		for (const auto& plane : m_PlaneGeometries)
		{
			if (GeometryUtils::HitTest_Plane(plane, ray)) return true;
		}

		for (const auto& sphere : m_SphereGeometries)
		{
			if (GeometryUtils::HitTest_Sphere(sphere, ray)) return true;
		}

		for(const auto& triangleMesh : m_TriangleMeshGeometries)
		{
			if (GeometryUtils::HitTest_TriangleMesh(triangleMesh, ray)) return true;
		}

		return false;
	}

#pragma region Scene Helpers
	Sphere* Scene::AddSphere(const Vector3& origin, float radius, unsigned char materialIndex)
	{
		Sphere s;
		s.origin = origin;
		s.radius = radius;
		s.materialIndex = materialIndex;

		m_SphereGeometries.emplace_back(s);
		return &m_SphereGeometries.back();
	}

	Plane* Scene::AddPlane(const Vector3& origin, const Vector3& normal, unsigned char materialIndex)
	{
		Plane p;
		p.origin = origin;
		p.normal = normal;
		p.materialIndex = materialIndex;

		m_PlaneGeometries.emplace_back(p);
		return &m_PlaneGeometries.back();
	}

	TriangleMesh* Scene::AddTriangleMesh(TriangleCullMode cullMode, unsigned char materialIndex)
	{
		TriangleMesh m{};
		m.cullMode = cullMode;
		m.materialIndex = materialIndex;

		m_TriangleMeshGeometries.emplace_back(m);
		return &m_TriangleMeshGeometries.back();
	}

	Light* Scene::AddPointLight(const Vector3& origin, float intensity, const ColorRGB& color)
	{
		Light l;
		l.origin = origin;
		l.intensity = intensity;
		l.color = color;
		l.type = LightType::Point;

		m_Lights.emplace_back(l);
		return &m_Lights.back();
	}

	Light* Scene::AddDirectionalLight(const Vector3& direction, float intensity, const ColorRGB& color)
	{
		Light l;
		l.direction = direction;
		l.intensity = intensity;
		l.color = color;
		l.type = LightType::Directional;

		m_Lights.emplace_back(l);
		return &m_Lights.back();
	}

	unsigned char Scene::AddMaterial(Material* pMaterial)
	{
		m_Materials.push_back(pMaterial);
		return static_cast<unsigned char>(m_Materials.size() - 1);
	}
#pragma endregion
#pragma endregion

#pragma region PLANE SCENE

	void Scene_Plane::Initialize()
	{
		sceneName = "Plane Scene";
		m_Camera.origin = { 0,3,-9 };
		m_Camera.fovAngle = 45.f;

		const unsigned char matId_SolidColor_Red = AddMaterial(new Material_SolidColor(colors::Red));
		const unsigned char matId_SolidColor_Blue = AddMaterial(new Material_SolidColor(colors::Blue));
		const unsigned char matId_SolidColor_Green = AddMaterial(new Material_SolidColor(colors::Green));
		const unsigned char matId_SolidColor_Yellow = AddMaterial(new Material_SolidColor(colors::Yellow));

		AddPlane(Vector3{ 0.f, 0.f, 10.f }, Vector3{ 0.f, 0.f, -1.f }, matId_SolidColor_Red);
		AddPlane(Vector3{ 0.f, 0.f, 0.f }, Vector3{ 0.f, 1.f, 0.f }, matId_SolidColor_Blue);
		AddPlane(Vector3{ 0.f, 10.f, 0.f }, Vector3{ 0.f, -1.f, 0.f }, matId_SolidColor_Green);
		AddPlane(Vector3{ 5.f, 0.f, 0.f }, Vector3{ -1.f, 0.f, 0.f }, matId_SolidColor_Yellow);
		AddPlane(Vector3{ -5.f, 0.f, 0.f }, Vector3{ 1.f, 0.f, 0.f }, matId_SolidColor_Yellow);
	}
	void Scene_Plane::Update(Timer* pTimer)
	{
		Scene::Update(pTimer);
	}
#pragma endregion

#pragma region SPHERE SCENE

	void Scene_Sphere::Initialize()
	{
		sceneName = "Sphere Scene";
		m_Camera.origin = { 0,3,-9 };
		m_Camera.fovAngle = 45.f;

		const unsigned char matId_SolidColor_Red = AddMaterial(new Material_SolidColor(colors::Red));
		const unsigned char matId_SolidColor_Blue = AddMaterial(new Material_SolidColor(colors::Blue));
		const unsigned char matId_SolidColor_Green = AddMaterial(new Material_SolidColor(colors::Green));
		const unsigned char matId_SolidColor_Yellow = AddMaterial(new Material_SolidColor(colors::Yellow)); 
		const unsigned char matId_SolidColor_Purple = AddMaterial(new Material_SolidColor(ColorRGB{ 0.7f, 0.2f, 0.9f }));

		AddSphere(Vector3{ -2.4f, 1.8f, -2.f }, 2.35f, matId_SolidColor_Red);
		AddSphere(Vector3{ -3.65f, 6.3f, 1.5f }, 2.f, matId_SolidColor_Blue);
		AddSphere(Vector3{ -1.65f, 4.3f, -1.f }, 0.5f, matId_SolidColor_Green);
		AddSphere(Vector3{ 2.66f, 5.28f, 10.f }, 5.f, matId_SolidColor_Yellow);
		AddSphere(Vector3{ 5.06f, -5.15f, 30.f }, 1.5f, matId_SolidColor_Purple);
	}
	void Scene_Sphere::Update(Timer* pTimer)
	{
		Scene::Update(pTimer);
	}
#pragma endregion

#pragma region TRIANGLE SCENE
	void Scene_Triangle::Initialize()
	{
		sceneName = "Triangle Scene";
		m_Camera.origin = { 0, 3, -9 };
		m_Camera.fovAngle = 45.f;

		const auto red = AddMaterial(new Material_SolidColor(colors::Red));
		const auto green = AddMaterial(new Material_SolidColor(colors::Green));
		const auto blue = AddMaterial(new Material_SolidColor(colors::Blue));

		const Triangle baseTriangle{
			Vector3{ -.75f, 1.5f, 0.f },
			Vector3{ .75f, 0.f, 0.f },
			Vector3{ -.75f, 0.f, 0.f }
		};

		const auto addTriangle = [&](float x, unsigned char material, TriangleCullMode cullMode)
			{
				auto* mesh = AddTriangleMesh(cullMode, material);
				mesh->AppendTriangle(baseTriangle, true);
				mesh->Translate({ x, 2.25f, 0.f });
				mesh->UpdateAABB();
				mesh->UpdateTransforms();
			};

		addTriangle(-1.75f, red, TriangleCullMode::NoCulling);
		addTriangle(0.f, green, TriangleCullMode::BackFaceCulling);
		addTriangle(1.75f, blue, TriangleCullMode::FrontFaceCulling);
	}

	void Scene_Triangle::Update(Timer* pTimer)
	{
		Scene::Update(pTimer);

		const float yawAngle = pTimer->GetTotal() * 0.75f;
		for (auto& mesh : m_TriangleMeshGeometries)
		{
			mesh.RotateY(yawAngle);
			mesh.UpdateTransforms();
		}
	}
#pragma endregion


#pragma region BUNNY SCENE

	void Scene_Bunny::Initialize()
	{
		sceneName = "Bunny Scene";
		m_Camera.origin = { 0,3,-9 };
		m_Camera.fovAngle = 45.f;

		const auto matLambert_GrayBlue = AddMaterial(new Material_Lambert({ .49f, 0.57f, 0.57f }, 1.f));
		const auto matLambert_White = AddMaterial(new Material_Lambert(colors::White, 1.f));

		AddPlane(Vector3{ 0.f, 0.f, 10.f }, Vector3{ 0.f, 0.f, -1.f }, matLambert_GrayBlue);
		AddPlane(Vector3{ 0.f, 0.f, 0.f }, Vector3{ 0.f, 1.f, 0.f }, matLambert_GrayBlue);
		AddPlane(Vector3{ 0.f, 10.f, 0.f }, Vector3{ 0.f, -1.f, 0.f }, matLambert_GrayBlue);
		AddPlane(Vector3{ 5.f, 0.f, 0.f }, Vector3{ -1.f, 0.f, 0.f }, matLambert_GrayBlue);
		AddPlane(Vector3{ -5.f, 0.f, 0.f }, Vector3{ 1.f, 0.f, 0.f }, matLambert_GrayBlue);


		m_BunnyMesh = AddTriangleMesh(TriangleCullMode::NoCulling, matLambert_White);
		Utils::ParseOBJ("Resources/lowpoly_bunny.obj",
			m_BunnyMesh->positions,
			m_BunnyMesh->normals,
			m_BunnyMesh->indices);

		m_BunnyMesh->UpdateAABB();
		m_BunnyMesh->UpdateTransforms();

		m_BunnyMesh->Scale({ 2.f, 2.f, 2.f });
		m_BunnyMesh->Translate({ .0f,0.f,0.f });



		AddPointLight(Vector3{ 0.f, 5.f, 5.f }, 50.f, ColorRGB{ 1.f, .61f, .45f });
		AddPointLight(Vector3{ -2.5f, 5.f, -5.f }, 70.f, ColorRGB{ 1.f, .8f, .45f });
		AddPointLight(Vector3{ 2.5f, 2.5f, -5.f }, 50.f, ColorRGB{ .34f, .47f, .68f });
	}
	void Scene_Bunny::Update(Timer* pTimer)
	{
		Scene::Update(pTimer);

		const auto yawAngle = (cos(pTimer->GetTotal()) + 1.f) / 2.f * PI_2;
		m_BunnyMesh->RotateY(yawAngle);
		m_BunnyMesh->UpdateTransforms();
	}
#pragma endregion
}
