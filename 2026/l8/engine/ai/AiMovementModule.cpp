#include "AiMovementModule.hpp"

#include "engine/ecs/components/Component_AiAgent.hpp"
#include "engine/ecs/components/Component_Animatable.hpp"
#include "engine/ecs/components/Component_RigidBody.hpp"

namespace engine::ai
{
	void CAiMovementModule::Load(const nlohmann::json& _json)
	{
		m_IdleAnimation = _json.value("IdleAnimation", "");
		m_WalkAnimation = _json.value("WalkAnimation", "");
	}

	void CAiMovementModule::Frame(SAiContext& _ctx)
	{
		const auto* agent = _ctx.Entities.FindComponent<engine::ecs::components::SCoAiAgent>(_ctx.Self);
		if (const engine::ai::IAiModule* animation_module = agent && agent->Modules ? agent->Modules->GetAnimationModule() : nullptr; animation_module && animation_module != this)
		{
			return;
		}

		auto* animatable = _ctx.Entities.FindComponent<engine::ecs::components::SCoAnimatable>(_ctx.Self);
		const auto* direction = _ctx.Entities.FindComponent<engine::ecs::components::SCoDirection>(_ctx.Self);
		const auto* body = _ctx.Entities.FindComponent<engine::ecs::components::SCoRigidBody>(_ctx.Self);
		if (!animatable || !direction || !body)
		{
			return;
		}

		const bool moving = body->Velocity.length() > 0.f;
		const std::string& pattern = moving ? m_WalkAnimation : m_IdleAnimation;
		if (!pattern.empty())
		{
			animatable->Play(FindAnimationSequence(pattern, direction->Direction));
		}
	}

	std::string CAiMovementModule::FindAnimationSequence(std::string_view _pattern, engine::ecs::components::EDirection _direction)
	{
		std::string_view suffix = "down";
		switch (_direction)
		{
		case engine::ecs::components::EDirection::Up: suffix = "up"; break;
		case engine::ecs::components::EDirection::Left: suffix = "left"; break;
		case engine::ecs::components::EDirection::Right: suffix = "right"; break;
		default: break;
		}

		std::string result(_pattern);
		if (const size_t pos = result.find(DIRECTION_TOKEN); pos != std::string::npos)
		{
			result.replace(pos, DIRECTION_TOKEN.size(), suffix);
		}

		return result;
	}
}