#include "StarfieldComponent.h"

#include "Renderer.h"
#include "Camera.h"

#include <glm/glm.hpp>
#include <cmath>

gravity::StarfieldComponent::StarfieldComponent(ge::GameObject* owner, ge::Texture2D* texture, float tileSize)
	:ge::Component::Component(owner),
	m_Texture{ texture },
	m_TileSize{ tileSize }
{
}

void gravity::StarfieldComponent::RenderComponent() const
{
	if (!m_Texture || m_TileSize <= 0.f)
		return;

	auto& renderer{ ge::Renderer::GetInstance() };

	const auto* camera{ renderer.GetActiveCamera() };
	if (!camera)
		return;
	
	//
	const glm::vec2 cameraPosition{ camera->GetPosition() };
	const float zoom{ camera->GetZoom() };

	const auto viewport{ renderer.GetWindowDesignSize() };
	const glm::vec2 viewportSize{ viewport.first, viewport.second };

	// Visible world-space rectangle view
	const glm::vec2 halfView{ viewportSize / (2.f * zoom) };
	const glm::vec2 minWorld{ cameraPosition - halfView };
	const glm::vec2 maxWorld{ cameraPosition + halfView };

	// Visible tile indices
	const int minTileX{ static_cast<int>(std::floor(minWorld.x / m_TileSize)) };
	const int maxTileX{ static_cast<int>(std::floor(maxWorld.x / m_TileSize)) };
	const int minTileY{ static_cast<int>(std::floor(minWorld.y / m_TileSize)) };
	const int maxTileY{ static_cast<int>(std::floor(maxWorld.y / m_TileSize)) };

	for (int x{ minTileX }; x <= maxTileX; ++x)
	{
		for (int y{ minTileY }; y <= maxTileY; ++y)
		{
			const float worldX{ x * m_TileSize };
			const float worldY{ y * m_TileSize };

			renderer.RenderTexture(*m_Texture, worldX, worldY, m_TileSize, m_TileSize);
		}
	}
}
