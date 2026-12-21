#pragma once
#include "Components/Component.h"
#include "Texture2D.h"

namespace gravity
{
	/*
	* Render textures by determining the camera's view.
	*/
	class StarfieldComponent final : public ge::Component
	{
	public:
		// ---- TYPE IDENTIFIER ----
		// Every Train Instance shares the same component type ID
		static constexpr ge::ComponentTypeID StaticTypeID{ 4 };

		StarfieldComponent(ge::GameObject* owner, ge::Texture2D* texture, float tileSize);

		virtual void UpdateComponent(float) override {}
		virtual void FixedUpdateComponent(float) override {}
		virtual void RenderComponent() const override;

	private:
		ge::Texture2D* m_Texture; // Doesn't own
		float m_TileSize;
	};
}