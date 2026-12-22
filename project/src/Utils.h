#pragma once
#include <fstream>
#include "Math.h"
#include "DataTypes.h"
#include <cmath>
#include <flyfish/FlyFish.h>

namespace dae
{
	namespace GeometryUtils
	{
#pragma region Sphere HitTest
		//SPHERE HIT-TESTS
		inline bool HitTest_Sphere(const Sphere& sphere, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			const auto& origin = ray.origin;
			const auto direction = ray.Direction();
			const auto& center = sphere.origin;

			if (!(sphere.radius > 0.f) || !std::isfinite(sphere.radius))
				return false;

			const float speed = ray.line.Norm();
			if (!(speed > 0.f) || !std::isfinite(speed))
				return false;

			const auto line = ray.line / speed;
			const auto perpendicularPlane = line | center;
			const auto homogeneousFoot = line ^ perpendicularPlane;
			const float weight = homogeneousFoot.e123();

			if (weight == 0.f || !std::isfinite(weight))
				return false;

			const auto foot = homogeneousFoot / weight;
			const float distanceToLine = (foot - center).VNorm();
			const float halfChordSquared =
				sphere.radius * sphere.radius - distanceToLine * distanceToLine;

			if (!std::isfinite(halfChordSquared) || halfChordSquared < 0.f)
				return false;

			const auto originToFoot = foot - origin;
			const float along =
				(originToFoot.e032() * direction.e032() +
					originToFoot.e013() * direction.e013() +
					originToFoot.e021() * direction.e021()) / speed;

			const float halfChord = std::sqrt(halfChordSquared);
			float t = (along - halfChord) / speed;

			if (!std::isfinite(t) || t < ray.min || t >= ray.max)
			{
				t = (along + halfChord) / speed;
				if (!std::isfinite(t) || t < ray.min || t >= ray.max)
					return false;
			}

			if (!ignoreHitRecord)
			{
				const auto point = origin + direction * t;
				const auto normal = point - center;
				const float normalLength = normal.VNorm();

				if (!(normalLength > 0.f) || !std::isfinite(normalLength))
					return false;

				hitRecord.didHit = true;
				hitRecord.t = t;
				hitRecord.origin = point;
				hitRecord.normal = normal / normalLength;
				hitRecord.materialIndex = sphere.materialIndex;
			}

			return true;
		}

		inline bool HitTest_Sphere(const Sphere& sphere, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_Sphere(sphere, ray, temp, true);
		}
#pragma endregion
#pragma region Plane HitTest
		//PLANE HIT-TESTS
		inline bool HitTest_Plane(const Plane& plane, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			const auto intersection = ray.line ^ plane.origin;
			const float weight = intersection.e123();

			if (weight == 0.f || !std::isfinite(weight))
				return false;

			const float t = -(plane.origin ^ ray.origin).e0123() / weight;
			if (!std::isfinite(t) || t < ray.min || t >= ray.max)
				return false;

			if (!ignoreHitRecord)
			{
				const auto point = intersection / weight;
				if (!std::isfinite(point.e032()) ||
					!std::isfinite(point.e013()) ||
					!std::isfinite(point.e021()))
					return false;

				hitRecord.didHit = true;
				hitRecord.t = t;
				hitRecord.origin = point;
				hitRecord.normal = flyfish::TriVector::Direction(
					plane.origin.e1(), plane.origin.e2(), plane.origin.e3());
				hitRecord.materialIndex = plane.materialIndex;
			}

			return true;
		}

		inline bool HitTest_Plane(const Plane& plane, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_Plane(plane, ray, temp, true);
		}
#pragma endregion
#pragma region Triangle HitTest
		//TRIANGLE HIT-TESTS
		inline bool HitTest_Triangle(const Triangle& triangle, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			const float s0 = (ray.line ^ triangle.edge0).e0123();
			const float s1 = (ray.line ^ triangle.edge1).e0123();

			if (!std::isfinite(s0) || !std::isfinite(s1))
				return false;

			if ((s0 < 0.f && s1 > 0.f) || (s0 > 0.f && s1 < 0.f))
				return false;

			const float s2 = (ray.line ^ triangle.edge2).e0123();

			if (!std::isfinite(s2))
				return false;

			if ((s2 < 0.f && (s0 > 0.f || s1 > 0.f)) ||
				(s2 > 0.f && (s0 < 0.f || s1 < 0.f)))
				return false;

			const auto intersection = ray.line ^ triangle.plane;
			const float weight = intersection.e123();

			if (!std::isfinite(weight) || AreEqual(weight, 0.f))
				return false;

			if (triangle.cullMode == TriangleCullMode::BackFaceCulling && weight > 0.f)
				return false;
			if (triangle.cullMode == TriangleCullMode::FrontFaceCulling && weight < 0.f)
				return false;

			const float t = -(triangle.plane ^ ray.origin).e0123() / weight;
			if (!std::isfinite(t) || t < ray.min || t >= ray.max)
				return false;

			if (!ignoreHitRecord)
			{
				const auto point = intersection / weight;
				if (!std::isfinite(point.e032()) ||
					!std::isfinite(point.e013()) ||
					!std::isfinite(point.e021()))
					return false;

				hitRecord.didHit = true;
				hitRecord.t = t;
				hitRecord.origin = point;
				hitRecord.normal = triangle.normal;
				hitRecord.materialIndex = triangle.materialIndex;
			}

			return true;
		}

		inline bool HitTest_Triangle(const Triangle& triangle, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_Triangle(triangle, ray, temp, true);
		}
#pragma endregion
#pragma region TriangeMesh HitTest
		inline bool SlabTest_TriangleMesh(const TriangleMesh& mesh, const Ray& ray)
		{
			float tMin = ray.min;
			float tMax = ray.max;

			for (int axis = 0; axis < 3; ++axis)
			{
				const float origin = ray.origin[axis]; 
				const float direction = ray.line[axis + 3];
				const float boxMin = mesh.worldBounds.min[axis];
				const float boxMax = mesh.worldBounds.max[axis];

				if (direction == 0.0f)
				{
					if (origin < boxMin || origin > boxMax)
						return false;
					continue;
				}

				float t1 = (boxMin - origin) / direction;
				float t2 = (boxMax - origin) / direction;

				if (t1 > t2)
					std::swap(t1, t2);

				tMin = std::max(tMin, t1);
				tMax = std::min(tMax, t2);

				if (tMin > tMax)
					return false;
			}

			return true;
		}

		inline bool HitTest_TriangleMesh(const TriangleMesh& mesh, const Ray& ray, HitRecord& hitRecord, bool ignoreHitRecord = false)
		{
			if (mesh.useAABB && !SlabTest_TriangleMesh(mesh, ray))
				return false;

			HitRecord closest{};
			bool found = false;

			for (const Triangle& triangle : mesh.triangles)
			{
				HitRecord candidate{};
				if (!HitTest_Triangle(triangle, ray, candidate, ignoreHitRecord))
					continue;

				if (ignoreHitRecord)
					return true;

				if (candidate.t < closest.t)
				{
					closest = candidate;
					found = true;
				}
			}

			if (found)
			{
				closest.materialIndex = mesh.materialIndex;
				hitRecord = closest;
			}

			return found;
		}

		inline bool HitTest_TriangleMesh(const TriangleMesh& mesh, const Ray& ray)
		{
			HitRecord temp{};
			return HitTest_TriangleMesh(mesh, ray, temp, true);
		}
#pragma endregion
	}

	namespace LightUtils
	{
		//Direction from target to light
		inline Vector3 GetDirectionToLight(const Light& light, const Vector3 origin)
		{
			return light.origin - origin;
		}

		inline ColorRGB GetRadiance(const Light& light, const Vector3& target)
		{
			return light.color * (light.intensity / (light.origin - target).SqrMagnitude());
		}
	}

	namespace Utils
	{
		//Just parses vertices and indices
#pragma warning(push)
#pragma warning(disable : 4505) //Warning unreferenced local function
		static bool ParseOBJ(const std::string& filename,
			std::vector<flyfish::TriVector>& positions,
			std::vector<int>& indices)
		{
			std::ifstream file(filename);
			if (!file)
				return false;

			std::vector<flyfish::TriVector> loadedPositions;
			std::vector<int> loadedIndices;
			std::string line;

			while (std::getline(file, line))
			{
				std::istringstream input(line);
				std::string command;
				input >> command;

				if (command == "v")
				{
					float x{}, y{}, z{};
					if (!(input >> x >> y >> z) ||
						!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
						return false;

					loadedPositions.push_back(flyfish::TriVector::Point(x, y, z));
				}
				else if (command == "f")
				{
					int i0{}, i1{}, i2{};
					std::string extra;

					if (!(input >> i0 >> i1 >> i2) ||
						i0 <= 0 || i1 <= 0 || i2 <= 0)
						return false;

					if ((input >> extra) && extra[0] != '#')
						return false;

					loadedIndices.push_back(i0 - 1);
					loadedIndices.push_back(i1 - 1);
					loadedIndices.push_back(i2 - 1);
				}
			}

			if (file.bad() || loadedPositions.empty() || loadedIndices.empty())
				return false;

			for (const int index : loadedIndices)
			{
				if (static_cast<size_t>(index) >= loadedPositions.size())
					return false;
			}

			positions = std::move(loadedPositions);
			indices = std::move(loadedIndices);
			return true;
		}
#pragma warning(pop)
	}
}