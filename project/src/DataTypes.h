#pragma once
#include <stdexcept>
#include <vector>
#include <algorithm>
#include <cmath>
#include <utility>
#include <climits>
#include "Math.h"
#include <flyfish/FlyFish.h>

namespace dae
{

	using MaterialId = uint16_t;

#pragma region GEOMETRY
	struct Sphere final
	{
		flyfish::TriVector origin{};
		float radius{};

		MaterialId materialIndex{ 0 };
	};

	struct Plane final
	{
		flyfish::Vector origin{};

		MaterialId materialIndex{ 0 };
	};

	enum class TriangleCullMode
	{
		FrontFaceCulling,
		BackFaceCulling,
		NoCulling
	};

	struct Triangle final
	{
		flyfish::TriVector v0{};
		flyfish::TriVector v1{};
		flyfish::TriVector v2{};

		flyfish::BiVector edge0{};
		flyfish::BiVector edge1{};
		flyfish::BiVector edge2{};
		flyfish::Vector plane{};
		flyfish::TriVector normal{};

		TriangleCullMode cullMode{ TriangleCullMode::NoCulling };
		MaterialId materialIndex{ 0 };

		void Build()
		{
			edge0 = flyfish::BiVector::LineFromPoints(v0, v1);
			edge1 = flyfish::BiVector::LineFromPoints(v1, v2);
			edge2 = flyfish::BiVector::LineFromPoints(v2, v0);

			const auto unnormalizedPlane = -(edge0 & v2);
			const float length = unnormalizedPlane.Norm();

			if (!(length > 0.f) || !std::isfinite(length))
				throw std::invalid_argument("Mesh contains a degenerate triangle");

			plane = unnormalizedPlane / length;
			normal = flyfish::TriVector::Direction(
				plane.e1(), plane.e2(), plane.e3());
		}
	};

	struct AABB final
	{
		flyfish::TriVector min{};
		flyfish::TriVector max{};
	};

	struct TriangleMesh final
	{
		void Rebuild()
		{
			if (positions.empty() || indices.empty() || indices.size() % 3 != 0)
				throw std::invalid_argument("Mesh must contain indexed triangles");

			if (!(uniformScale > 0.f) || !std::isfinite(uniformScale))
				throw std::invalid_argument("Mesh scale must be positive and finite");

			// transform must be a finite, invertible rigid motor.
			const auto inverse = ~transform;

			std::vector<flyfish::TriVector> worldPositions;
			worldPositions.reserve(positions.size());

			for (const auto& p : positions)
			{
				if (p.e123() != 1.f ||
					!std::isfinite(p.e032()) ||
					!std::isfinite(p.e013()) ||
					!std::isfinite(p.e021()))
					throw std::invalid_argument("Invalid mesh point");

				const auto scaled = flyfish::TriVector::Point(
					p.e032() * uniformScale,
					p.e013() * uniformScale,
					p.e021() * uniformScale);

				const auto world = (transform * scaled * inverse).Grade3();
				if (!std::isfinite(world.e032()) ||
					!std::isfinite(world.e013()) ||
					!std::isfinite(world.e021()) ||
					!std::isfinite(world.e123()) ||
					world.e123() == 0.f)
					throw std::invalid_argument("Invalid transformed mesh point");

				const auto point = world / world.e123();
				if (!std::isfinite(point.e032()) ||
					!std::isfinite(point.e013()) ||
					!std::isfinite(point.e021()))
					throw std::invalid_argument("Invalid normalized mesh point");

				worldPositions.push_back(point);
			}

			AABB bounds{ worldPositions.front(), worldPositions.front() };
			for (const auto& p : worldPositions)
			{
				for (int axis = 0; axis < 3; ++axis)
				{
					bounds.min[axis] = std::min(bounds.min[axis], p[axis]);
					bounds.max[axis] = std::max(bounds.max[axis], p[axis]);
				}
			}

			std::vector<Triangle> builtTriangles;
			builtTriangles.reserve(indices.size() / 3);

			for (size_t i = 0; i < indices.size(); i += 3)
			{
				for (size_t j = 0; j < 3; ++j)
				{
					if (indices[i + j] < 0 ||
						static_cast<size_t>(indices[i + j]) >= worldPositions.size())
						throw std::invalid_argument("Mesh index out of range");
				}

				Triangle triangle{};
				triangle.v0 = worldPositions[indices[i]];
				triangle.v1 = worldPositions[indices[i + 1]];
				triangle.v2 = worldPositions[indices[i + 2]];
				triangle.cullMode = cullMode;
				triangle.Build();
				builtTriangles.push_back(triangle);
			}

			worldBounds = bounds;
			triangles = std::move(builtTriangles);
		}

		void AppendTriangle(const Triangle& triangle)
		{
			if (positions.size() > static_cast<size_t>(INT_MAX) - 3)
				throw std::overflow_error("Too many mesh vertices");

			const int first = static_cast<int>(positions.size());

			positions.push_back(triangle.v0);
			positions.push_back(triangle.v1);
			positions.push_back(triangle.v2);

			indices.push_back(first);
			indices.push_back(first + 1);
			indices.push_back(first + 2);

			// Existing cached triangles no longer represent the mesh.
			triangles.clear();
		}

		// Local-space geometry.
		std::vector<flyfish::TriVector> positions{};
		std::vector<int> indices{};

		// Built from the transformed vertices before rendering.
		std::vector<Triangle> triangles{};

		AABB localBounds{};
		AABB worldBounds{};

		flyfish::Motor transform{ 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
		float uniformScale{ 1.f };

		TriangleCullMode cullMode{ TriangleCullMode::BackFaceCulling };
		MaterialId materialIndex{ 0 };
		bool useAABB{ true };
	};
#pragma endregion
#pragma region LIGHT
	enum class LightType
	{
		Point,
		Directional
	};

	struct Light final
	{
		Vector3 origin{};
		Vector3 direction{};
		ColorRGB color{};
		float intensity{};

		LightType type{};
	};
#pragma endregion
#pragma region MISC
	struct Ray
	{
		flyfish::TriVector origin;
		flyfish::BiVector line;

		float min{ 0.0001f };
		float max{ FLT_MAX };

		Ray(const flyfish::TriVector& rayOrigin,
			const flyfish::TriVector& rayDirection)
			: origin{ rayOrigin },
			line{ flyfish::BiVector::LineFromPoints(rayOrigin, rayDirection) }
		{}

		flyfish::TriVector Direction() const
		{
			return flyfish::TriVector::Direction(
				line.e23(), line.e31(), line.e12());
		}
	};

	struct HitRecord final
	{
		flyfish::TriVector origin{};
		flyfish::TriVector normal{};
		float t = FLT_MAX;

		bool didHit{ false };
		MaterialId materialIndex{ 0 };
	};
#pragma endregion
}