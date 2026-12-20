#pragma once
#include "Components/Component.h"
#include "Font.h"

#include <SDL3/SDL.h>
#include <functional>
#include <string>

namespace ge
{
	class GameObject;
	class TextComponent;
}

namespace gravity
{

	/*
	* 
	*/
	class HUDUpdatingComponent final : public ge::Component
	{
	public:
		// ---- TYPE IDENTIFIER ----
		// Every Simulation Component Instance shares the same component type ID
		static constexpr ge::ComponentTypeID StaticTypeID{ 3 };

		HUDUpdatingComponent(ge::GameObject* owner, std::function<std::string()> updatingTextFunc,
			const std::string& textBefore = "", const std::string& textAfter = "", SDL_Color color = {255, 200, 0, 255});

		virtual void UpdateComponent(float) override;
		virtual void FixedUpdateComponent(float) override {}
		virtual void RenderComponent() const override {}

	private:
		std::string m_FinalText{};

		const std::string m_TextBefore;
		const std::string m_TextAfter;
		const std::function<std::string()> m_UpdatingTextFunc;

		ge::TextComponent* m_pTextComponent{ nullptr };
		float m_ChangeTimer{ 0.f };

		static constexpr float ChangeInterval{ 0.25f };

		const SDL_Color m_TextColor;

	};
}