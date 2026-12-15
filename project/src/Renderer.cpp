//External includes
#include "SDL.h"
#include "SDL_surface.h"
#include <iostream>

//Project includes
#include "Renderer.h"
#include "Math.h"
#include "Matrix.h"
#include "Material.h"
#include "Scene.h"
#include "Utils.h"
#include <execution>

#define PARALLEL_EXECUTION

using namespace dae;

Renderer::Renderer(SDL_Window * pWindow) :
	m_pWindow(pWindow),
	m_pBuffer(SDL_GetWindowSurface(pWindow))
{
	//Initialize
	SDL_GetWindowSize(pWindow, &m_Width, &m_Height);
	m_pBufferPixels = static_cast<uint32_t*>(m_pBuffer->pixels);
}

void Renderer::Render(Scene* pScene) const
{
	Camera& camera = pScene->GetCamera();
	const Matrix& cameraToWorld = camera.CalculateCameraToWorld();

	const float aspectRatio = static_cast<float>(m_Width) / static_cast<float>(m_Height);

	const float fov = tan(camera.fovAngle * TO_RADIANS / 2);

#if defined(PARALLEL_EXECUTION)
	//Parallel logic
	const uint32_t amountOfPixels{ uint32_t(m_Width * m_Height) };
	std::vector<uint32_t> pixelIndices{};

	pixelIndices.reserve(amountOfPixels);
	for (uint32_t idx{}; idx < amountOfPixels; idx++) pixelIndices.emplace_back(idx);

	std::for_each(std::execution::par, pixelIndices.begin(), pixelIndices.end(), [&](const uint32_t i) {
		RenderPixel(pScene, i, fov, aspectRatio, cameraToWorld, camera.origin);
		});
#else
	//Synchronous logic (no threading)
	const uint32_t amountOfPixels{ uint32_t(m_Width * m_Height) };
	for (int pixelIndex{}; pixelIndex < amountOfPixels; ++pixelIndex)
	{
		RenderPixel(pScene, pixelIndex, fov, aspectRatio, cameraToWorld, camera.origin);
	}
#endif

	//@END
	//Update SDL Surface
	SDL_UpdateWindowSurface(m_pWindow);
}

void Renderer::RenderPixel(const Scene* pScene, uint32_t pixelIndex, float fov, float aspectRatio, const Matrix& cameraToWorld, const Vector3& cameraOrigin) const
{
	const auto& materials = pScene->GetMaterials();
	const auto& lights = pScene->GetLights();

	const uint32_t px{ pixelIndex % m_Width }, py{ pixelIndex / m_Width };

	Vector3 rayDirection{ 0,0,1.f };
	rayDirection.x = ((2 * ((px + 0.5f) / m_Width)) - 1) * aspectRatio * fov;
	rayDirection.y = (1 - 2 * ((py + 0.5f) / m_Height)) * fov;

	rayDirection = cameraToWorld.TransformVector(rayDirection);
	rayDirection.Normalize();

	ColorRGB finalColor{};

	Ray viewRay{ cameraOrigin, rayDirection };

	HitRecord closestHit{};
	pScene->GetClosestHit(viewRay, closestHit);

	if (closestHit.didHit)
	{
		finalColor = materials[closestHit.materialIndex]->Shade();
	}

	//Update Color in Buffer
	finalColor.MaxToOne();

	m_pBufferPixels[px + (py * m_Width)] = SDL_MapRGB(m_pBuffer->format,
		static_cast<uint8_t>(finalColor.r * 255),
		static_cast<uint8_t>(finalColor.g * 255),
		static_cast<uint8_t>(finalColor.b * 255));

}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBuffer, "RayTracing_Buffer.bmp");
}