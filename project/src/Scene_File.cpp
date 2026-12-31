#include "Scene.h"
#include "Material.h"
#include "Utils.h"

#include <nlohmann/json.hpp>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

namespace
{
    using json = nlohmann::json;

    float ReadFloat(const json& value)
    {
        if (!value.is_number())
            throw std::runtime_error("Expected a number.");

        const double number = value.get<double>();

        if (!std::isfinite(number) ||
            std::abs(number) > std::numeric_limits<float>::max())
        {
            throw std::runtime_error("Number is outside the float range.");
        }

        return static_cast<float>(number);
    }

    dae::Vector3 ReadVector3(const json& value)
    {
        if (!value.is_array() || value.size() != 3)
            throw std::runtime_error("Expected an array of three numbers.");

        return {
            ReadFloat(value.at(0)),
            ReadFloat(value.at(1)),
            ReadFloat(value.at(2))
        };
    }

    const json& ReadArray(const json& object, const char* name)
    {
        const auto& value = object.at(name);

        if (!value.is_array())
            throw std::runtime_error(std::string(name) + " must be an array.");

        return value;
    }

    dae::TriangleCullMode ReadCullMode(const json& object)
    {
        const auto mode = object.at("cull_mode").get<std::string>();

        if (mode == "none")
            return dae::TriangleCullMode::NoCulling;
        if (mode == "back")
            return dae::TriangleCullMode::BackFaceCulling;
        if (mode == "front")
            return dae::TriangleCullMode::FrontFaceCulling;

        throw std::runtime_error("Unknown cull mode: " + mode);
    }

    flyfish::TriVector Point(const dae::Vector3& v)
    {
        return flyfish::TriVector::Point(v.x, v.y, v.z);
    }
}

namespace dae
{
    void Scene_File::Initialize()
    {
        const std::filesystem::path scenePath = m_Path;
        std::ifstream input(scenePath);

        if (!input)
            throw std::runtime_error("Cannot open scene: " + m_Path);

        json scene;
        input >> scene;

        if (scene.at("version").get<int>() != 1)
            throw std::runtime_error("Unsupported scene version.");

        const auto& camera = scene.at("camera");
        m_Camera.origin = ReadVector3(camera.at("origin"));

        const auto forward = ReadVector3(camera.at("forward"));
        const float forwardLength =
            std::hypot(forward.x, forward.y, forward.z);
        const float horizontalLength = std::hypot(forward.x, forward.z);

        // Camera::CalculateCameraToWorld uses world Y as its up reference.
        if (!std::isfinite(forwardLength) || forwardLength < 0.0001f ||
            horizontalLength / forwardLength < 0.0001f)
        {
            throw std::runtime_error("Invalid camera forward direction.");
        }

        m_Camera.forward = forward / forwardLength;
        m_Camera.fovAngle = ReadFloat(camera.at("fov_degrees"));

        if (m_Camera.fovAngle <= 0.f || m_Camera.fovAngle >= 180.f)
            throw std::runtime_error("Camera FOV must be between 0 and 180.");

        const auto& materials = scene.at("materials");
        if (!materials.is_object())
            throw std::runtime_error("Materials must be an object.");

        std::map<std::string, MaterialId> materialIds;

        for (auto it = materials.begin(); it != materials.end(); ++it)
        {
            // Index 0 is already occupied by Scene's default material.
            if (m_Materials.size() > std::numeric_limits<MaterialId>::max())
                throw std::runtime_error("Too many materials.");

            const auto color = ReadVector3(it.value());

            if (color.x < 0.f || color.x > 1.f ||
                color.y < 0.f || color.y > 1.f ||
                color.z < 0.f || color.z > 1.f)
            {
                throw std::runtime_error("Material colors must be in [0, 1].");
            }

            auto material = std::make_unique<Material_SolidColor>(
                ColorRGB{ color.x, color.y, color.z });

            const MaterialId id = AddMaterial(material.get());
            material.release();
            materialIds.emplace(it.key(), id);
        }

        const auto materialId = [&](const json& object)
            {
                const auto name = object.at("material").get<std::string>();
                const auto it = materialIds.find(name);

                if (it == materialIds.end())
                    throw std::runtime_error("Unknown material: " + name);

                return it->second;
            };

        for (const auto& sphere : ReadArray(scene, "spheres"))
        {
            const auto center = ReadVector3(sphere.at("center"));
            const float radius = ReadFloat(sphere.at("radius"));

            if (radius <= 0.f)
                throw std::runtime_error("Sphere radius must be positive.");

            AddSphere(Point(center), radius, materialId(sphere));
        }

        for (const auto& plane : ReadArray(scene, "planes"))
        {
            const auto normal = ReadVector3(plane.at("normal"));
            const float d = ReadFloat(plane.at("d"));
            const float length = std::hypot(normal.x, normal.y, normal.z);

            // The generator produces unit normals; require that convention.
            if (!std::isfinite(length) || std::abs(length - 1.f) > 0.0001f)
                throw std::runtime_error("Plane normal must have unit length.");

            AddPlane(flyfish::Vector::Plane(normal.x, normal.y, normal.z, d),
                materialId(plane));
        }

        for (const auto& item : ReadArray(scene, "triangles"))
        {
            Triangle triangle{};
            triangle.v0 = Point(ReadVector3(item.at("v0")));
            triangle.v1 = Point(ReadVector3(item.at("v1")));
            triangle.v2 = Point(ReadVector3(item.at("v2")));

            auto* mesh = AddTriangleMesh(ReadCullMode(item), materialId(item));
            mesh->useAABB = false;
            mesh->AppendTriangle(triangle);
            mesh->Rebuild();
        }

        for (const auto& item : ReadArray(scene, "meshes"))
        {
            std::filesystem::path obj =
                item.at("obj").get<std::string>();

            if (obj.empty() || obj.is_absolute())
                throw std::runtime_error("OBJ path must be relative.");

            if (obj.extension().empty())
                obj += ".obj";

            const auto objPath = scenePath.parent_path() / obj;
            auto* mesh = AddTriangleMesh(ReadCullMode(item), materialId(item));

            if (!Utils::ParseOBJ(
                objPath.string(), mesh->positions, mesh->indices))
            {
                throw std::runtime_error("Cannot parse OBJ: " + objPath.string());
            }

            mesh->Rebuild();
        }
    }
}