#include "HUDUpdatingTextComponent.h"

#include "Components/TextComponent.h"
#include "GameObject.h"

#include <sstream>
#include <iomanip>
#include <utility>

gravity::HUDUpdatingComponent::HUDUpdatingComponent(ge::GameObject* owner, std::function<std::string()> updatingTextFunc,
	const std::string& textBefore, const std::string& textAfter, SDL_Color color)
	:ge::Component::Component(owner),
	m_TextBefore{ textBefore },
	m_TextAfter{ textAfter },
	m_UpdatingTextFunc{ std::move(updatingTextFunc) },
	m_TextColor{ color }
{
	if (!m_pTextComponent)
		m_pTextComponent = GetOwner()->GetComponent<ge::TextComponent>();
}

void gravity::HUDUpdatingComponent::UpdateComponent(float deltaTime)
{
	if (!m_pTextComponent)
		m_pTextComponent = GetOwner()->GetComponent<ge::TextComponent>();

	m_ChangeTimer += deltaTime;
	if (m_ChangeTimer >= ChangeInterval)
	{
		// Guard against nullptr TextComponent (if GameObject doesn't have TextComponent)
		if (m_pTextComponent)
		{
			// No format because of emscripten
			std::ostringstream ss;
			ss << m_TextBefore << m_UpdatingTextFunc() << m_TextAfter;
			m_pTextComponent->SetText(ss.str());
		}
	}
}
