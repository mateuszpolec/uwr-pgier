#pragma once

#include <optional>
#include <string>
#include <unordered_map>

#include <nlohmann/json.hpp>

#include "engine/core/Logger.hpp"
#include "engine/level/LevelTypes.hpp"

namespace engine::ai
{
	struct SNavAreaCosts
	{
		std::unordered_map<engine::level::ENavArea, float> Values;

		[[nodiscard]] std::optional<float> Find(engine::level::ENavArea _area) const
		{
			const auto it = Values.find(_area);
			return it != Values.end() ? std::optional<float>(it->second) : std::nullopt;
		}
	};

	inline void to_json(nlohmann::json& _j, const SNavAreaCosts& _costs)
	{
		_j = nlohmann::json::object();
		for (const auto& [area, cost] : _costs.Values)
		{
			_j[nlohmann::json(area).get<std::string>()] = cost;
		}
	}

	inline void from_json(const nlohmann::json& _j, SNavAreaCosts& _costs)
	{
		_costs.Values.clear();
		for (const auto& [name, cost] : _j.items())
		{
			const engine::level::ENavArea area = nlohmann::json(name).get<engine::level::ENavArea>();
			if (nlohmann::json(area).get<std::string>() != name)
			{
				LOG_WARN("AI: unknown nav area '{}'", name);
				continue;
			}

			_costs.Values[area] = cost.get<float>();
		}
	}
}