#pragma once
#include <string>
#include <vector>
#include "Math.h"
#include "DataTypes.h"
#include "Camera.h"

namespace dae
{
	//Forward Declarations
	class Timer;
	class Material;
	struct Plane;
	struct Sphere;
	struct Light;

	//Scene Base Class
	class Scene
	{
	public:
		Scene();
		virtual ~Scene();

		Scene(const Scene&) = delete;
		Scene(Scene&&) noexcept = delete;
		Scene& operator=(const Scene&) = delete;
		Scene& operator=(Scene&&) noexcept = delete;

		virtual void Initialize() = 0;
		virtual void Update(dae::Timer* pTimer)
		{
			m_Camera.Update(pTimer);
		}

		Camera& GetCamera() { return m_Camera; }
		void GetClosestHit(const Ray& ray, HitRecord& closestHit) const;
		bool DoesHit(const Ray& ray) const;

		const std::vector<Plane>& GetPlaneGeometries() const { return m_PlaneGeometries; }
		const std::vector<Sphere>& GetSphereGeometries() const { return m_SphereGeometries; }
		const std::vector<Light>& GetLights() const { return m_Lights; }
		const std::vector<Material*>& GetMaterials() const { return m_Materials; }

	protected:
		std::string	sceneName;

		std::vector<Plane> m_PlaneGeometries{};
		std::vector<Sphere> m_SphereGeometries{};
		std::vector<TriangleMesh> m_TriangleMeshGeometries{};
		std::vector<Light> m_Lights{};
		std::vector<Material*> m_Materials{};

		Camera m_Camera{};

		Sphere* AddSphere(const flyfish::TriVector& origin, float radius, unsigned char materialIndex = 0);
		Plane* AddPlane(const flyfish::Vector& plane, unsigned char materialIndex = 0);
		TriangleMesh* AddTriangleMesh(TriangleCullMode cullMode, unsigned char materialIndex = 0);

		Light* AddPointLight(const Vector3& origin, float intensity, const ColorRGB& color);
		Light* AddDirectionalLight(const Vector3& direction, float intensity, const ColorRGB& color);
		unsigned char AddMaterial(Material* pMaterial);
	};

	class Scene_File final : public Scene
	{
	public:
		explicit Scene_File(std::string path)
			: m_Path(std::move(path))
		{}

		void Initialize() override;

	private:
		std::string m_Path;
	};

	//+++++++++++++++++++++++++++++++++++++++++
	//PLANE Scene
	class Scene_Plane final : public Scene
	{
	public:
		Scene_Plane() = default;
		~Scene_Plane() override = default;

		Scene_Plane(const Scene_Plane&) = delete;
		Scene_Plane(Scene_Plane&&) noexcept = delete;
		Scene_Plane& operator=(const Scene_Plane&) = delete;
		Scene_Plane& operator=(Scene_Plane&&) noexcept = delete;

		void Initialize() override;
		void Update(Timer* pTimer) override;
	};

	//+++++++++++++++++++++++++++++++++++++++++
	//SPHERE Scene
	class Scene_Sphere final : public Scene
	{
	public:
		Scene_Sphere() = default;
		~Scene_Sphere() override = default;

		Scene_Sphere(const Scene_Sphere&) = delete;
		Scene_Sphere(Scene_Sphere&&) noexcept = delete;
		Scene_Sphere& operator=(const Scene_Sphere&) = delete;
		Scene_Sphere& operator=(Scene_Sphere&&) noexcept = delete;

		void Initialize() override;
		void Update(Timer* pTimer) override;
	};

	//+++++++++++++++++++++++++++++++++++++++++
	//TRIANGLE Scene
	class Scene_Triangle final : public Scene
	{
	public:
		void Initialize() override;
		void Update(Timer* pTimer) override;
	};

	//+++++++++++++++++++++++++++++++++++++++++
	//Bunny Scene
	class Scene_Bunny final : public Scene
	{
	public:
		Scene_Bunny() = default;
		~Scene_Bunny() override = default;

		Scene_Bunny(const Scene_Bunny&) = delete;
		Scene_Bunny(Scene_Bunny&&) noexcept = delete;
		Scene_Bunny& operator=(const Scene_Bunny&) = delete;
		Scene_Bunny& operator=(Scene_Bunny&&) noexcept = delete;

		void Initialize() override;
		void Update(Timer* pTimer) override;
	private:
		TriangleMesh* m_BunnyMesh{};
	};
}
