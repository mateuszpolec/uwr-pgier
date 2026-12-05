#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>
#include <SFML/System/Vector2.hpp>

#include "engine/ai/NavAreaCosts.hpp"

namespace engine::ecs::components
{
	struct SCoAiMovement
	{
		static constexpr std::string_view JSON_NAME = "AiMovement";
		///////////////////////////////////////////////////////////////////////////////////////
		float Speed = 96.f; // [px/s]
		float AcceptanceRadius = 8.f;
		float RepathInterval = 0.5f;
		std::string Layer;
		std::vector<std::string> BlockingLayers;
		engine::ai::SNavAreaCosts AreaCosts;

		///////////////////////////////////////////////////////////////////////////////////////
		// Runtime
		std::vector<sf::Vector2f> Path;
		size_t PathIndex = 0;
		std::optional<sf::Vector2f> Goal;
		float RepathTimer = 0.f;
	};
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SCoAiMovement, Speed, AcceptanceRadius, RepathInterval, Layer, BlockingLayers, AreaCosts)
}