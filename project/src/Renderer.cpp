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

	const uint32_t amountOfPixels = static_cast<uint32_t>(m_Width * m_Height);
	m_PixelIndices.reserve(amountOfPixels);

	for (uint32_t idx = 0; idx < amountOfPixels; ++idx)
	{
		m_PixelIndices.push_back(idx);
	}

	m_pBufferPixels = static_cast<uint32_t*>(m_pBuffer->pixels);
}

void Renderer::Render(Scene* pScene, bool present) const
{
	Camera& camera = pScene->GetCamera();
	const Matrix& cameraToWorld = camera.CalculateCameraToWorld();

	const auto rayOrigin = flyfish::TriVector::Point(
		camera.origin.x, camera.origin.y, camera.origin.z);

	const auto right = flyfish::TriVector::Direction(
		camera.right.x, camera.right.y, camera.right.z);

	const auto up = flyfish::TriVector::Direction(
		camera.up.x, camera.up.y, camera.up.z);

	const auto forward = flyfish::TriVector::Direction(
		camera.forward.x, camera.forward.y, camera.forward.z);

	const float aspectRatio = static_cast<float>(m_Width) / static_cast<float>(m_Height);

	const float fov = tan(camera.fovAngle * TO_RADIANS / 2);

#if defined(PARALLEL_EXECUTION)
	//Parallel logic
	std::for_each(
		std::execution::par,
		m_PixelIndices.begin(),
		m_PixelIndices.end(),
		[&](uint32_t pixelIndex)
		{
			RenderPixel(pScene, pixelIndex, fov, aspectRatio, rayOrigin, right, up, forward);
		});
#else
	//Synchronous logic (no threading)
	const uint32_t amountOfPixels{ uint32_t(m_Width * m_Height) };
	for (int pixelIndex{}; pixelIndex < amountOfPixels; ++pixelIndex)
	{
		RenderPixel(pScene, pixelIndex, fov, aspectRatio, rayOrigin, right, up, forward);
	}
#endif

	//@END
	//Update SDL Surface
	if (present)
	{
		SDL_UpdateWindowSurface(m_pWindow);
	}
}

void Renderer::RenderPixel(const Scene* pScene, uint32_t pixelIndex, float fov, float aspectRatio,
	const flyfish::TriVector& rayOrigin,
	const flyfish::TriVector& right,
	const flyfish::TriVector& up,
	const flyfish::TriVector& forward) const
{
	const auto& materials = pScene->GetMaterials();
	const auto& lights = pScene->GetLights();

	const uint32_t px{ pixelIndex % m_Width }, py{ pixelIndex / m_Width };

	const float x = (2.f * ((px + 0.5f) / m_Width) - 1.f)
		* aspectRatio * fov;
	const float y = (1.f - 2.f * ((py + 0.5f) / m_Height))
		* fov;

	const auto direction = right * x + up * y + forward;
	const auto unitDirection = direction / direction.VNorm();

	Ray viewRay{ rayOrigin, unitDirection };

	ColorRGB finalColor{};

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

bool Renderer::SaveBufferToImage(const std::string& sceneName) const
{
	return SDL_SaveBMP(m_pBuffer, ("PPGA_" + sceneName + ".bmp").c_str());
}