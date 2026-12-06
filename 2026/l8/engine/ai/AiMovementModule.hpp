#pragma once

#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include "engine/ai/AiModule.hpp"
#include "engine/ecs/components/Component_Direction.hpp"

namespace engine::ai
{
	class CAiMovementModule final : public IAiModule
	{
	public:

		static constexpr std::string_view NAME = "Movement";

		void Load(const nlohmann::json& _json) override;
		void Frame(SAiContext& _ctx) override;

	private:

		[[nodiscard]] static std::string FindAnimationSequence(std::string_view _pattern, engine::ecs::components::EDirection _direction);

	private:

		static constexpr std::string_view DIRECTION_TOKEN = "{dir}";

		std::string m_IdleAnimation;  // e.g. "dog_idle_{dir}"
		std::string m_WalkAnimation;  // e.g. "dog_walk_{dir}"
	};
}