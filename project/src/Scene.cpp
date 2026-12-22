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

	void Scene::GetClosestHit(const Ray& ray, HitRecord& closestHit) const
	{
		closestHit = HitRecord{};

		for (const auto& plane : m_PlaneGeometries)
		{
			HitRecord candidate{};
			if (GeometryUtils::HitTest_Plane(plane, ray, candidate) &&
				candidate.t < closestHit.t)
				closestHit = candidate;
		}

		for (const auto& sphere : m_SphereGeometries)
		{
			HitRecord candidate{};
			if (GeometryUtils::HitTest_Sphere(sphere, ray, candidate) &&
				candidate.t < closestHit.t)
				closestHit = candidate;
		}

		for (const auto& mesh : m_TriangleMeshGeometries)
		{
			HitRecord candidate{};
			if (GeometryUtils::HitTest_TriangleMesh(mesh, ray, candidate) &&
				candidate.t < closestHit.t)
				closestHit = candidate;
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
	Sphere* Scene::AddSphere(const flyfish::TriVector& origin, float radius,
		unsigned char materialIndex)
	{
		Sphere sphere{};
		sphere.origin = origin;
		sphere.radius = radius;
		sphere.materialIndex = materialIndex;

		m_SphereGeometries.push_back(sphere);
		return &m_SphereGeometries.back();
	}

	Plane* Scene::AddPlane(const flyfish::Vector& plane,
		unsigned char materialIndex)
	{
		Plane geometry{};
		geometry.origin = plane;
		geometry.materialIndex = materialIndex;

		m_PlaneGeometries.push_back(geometry);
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

		using flyfish::Vector;

		AddPlane(Vector::Plane(0.f, 0.f, -1.f, 10.f), matId_SolidColor_Red);
		AddPlane(Vector::Plane(0.f, 1.f, 0.f, 0.f), matId_SolidColor_Blue);
		AddPlane(Vector::Plane(0.f, -1.f, 0.f, 10.f), matId_SolidColor_Green);
		AddPlane(Vector::Plane(-1.f, 0.f, 0.f, 5.f), matId_SolidColor_Yellow);
		AddPlane(Vector::Plane(1.f, 0.f, 0.f, 5.f), matId_SolidColor_Yellow);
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

		AddSphere(flyfish::TriVector::Point( -2.4f, 1.8f, -2.f ), 2.35f, matId_SolidColor_Red);
		AddSphere(flyfish::TriVector::Point( -3.65f, 6.3f, 1.5f ), 2.f, matId_SolidColor_Blue);
		AddSphere(flyfish::TriVector::Point( -1.65f, 4.3f, -1.f ), 0.5f, matId_SolidColor_Green);
		AddSphere(flyfish::TriVector::Point( 2.66f, 5.28f, 10.f ), 5.f, matId_SolidColor_Yellow);
		AddSphere(flyfish::TriVector::Point( 5.06f, -5.15f, 30.f ), 1.5f, matId_SolidColor_Purple);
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
			flyfish::TriVector::Point(-0.75f, 1.5f, 0.f),
			flyfish::TriVector::Point(0.75f, 0.f, 0.f),
			flyfish::TriVector::Point(-0.75f, 0.f, 0.f)
		};

		const auto addTriangle = [&](float x, unsigned char material,
			TriangleCullMode cullMode)
			{
				auto* mesh = AddTriangleMesh(cullMode, material);
				mesh->AppendTriangle(baseTriangle);
				mesh->transform = flyfish::Motor::Translation(x, 2.25f, 0.f);
				mesh->Rebuild();
			};

		addTriangle(-1.75f, red, TriangleCullMode::NoCulling);
		addTriangle(0.f, green, TriangleCullMode::BackFaceCulling);
		addTriangle(1.75f, blue, TriangleCullMode::FrontFaceCulling);
	}

	void Scene_Triangle::Update(Timer* pTimer)
	{
		Scene::Update(pTimer);
	}
#pragma endregion


#pragma region BUNNY SCENE

	void Scene_Bunny::Initialize()
	{
		sceneName = "Bunny Scene";
		m_Camera.origin = { 0,3,-9 };
		m_Camera.fovAngle = 45.f;

		const auto white = AddMaterial(new Material_SolidColor(colors::White));

		m_BunnyMesh = AddTriangleMesh(TriangleCullMode::NoCulling, white);

		if (!Utils::ParseOBJ("Resources/lowpoly_bunny.obj",
			m_BunnyMesh->positions,
			m_BunnyMesh->indices))
		{
			throw std::runtime_error("Failed to load bunny mesh");
		}

		m_BunnyMesh->uniformScale = 2.f;
		m_BunnyMesh->Rebuild();
	}
	void Scene_Bunny::Update(Timer* pTimer)
	{
		Scene::Update(pTimer);
	}
#pragma endregion
}
