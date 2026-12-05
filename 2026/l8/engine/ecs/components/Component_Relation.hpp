#pragma once

#include <string>
#include <string_view>
#include <unordered_map>

#include <nlohmann/json.hpp>

#include "Component_Tags.hpp"

namespace engine::ecs::components
{
	enum class ERelation
	{
		Neutral,
		Friendly,
		Hostile
	};
	NLOHMANN_JSON_SERIALIZE_ENUM(ERelation, {
		{ ERelation::Neutral, "Neutral" },
		{ ERelation::Friendly, "Friendly" },
		{ ERelation::Hostile, "Hostile" }
		})

	struct SCoRelation
	{
		static constexpr std::string_view JSON_NAME = "Relation";
		///////////////////////////////////////////////////////////////////////////////////////
		std::unordered_map<std::string, ERelation> Values;

		[[nodiscard]] ERelation GetRelation(const SCoTags* _other) const
		{
			if (!_other)
			{
				return ERelation::Neutral;
			}

			ERelation result = ERelation::Neutral;
			for (const std::string& tag : _other->Values)
			{
				if (const auto it = Values.find(tag); it != Values.end() && it->second > result)
				{
					result = it->second;
				}
			}

			return result;
		}
	};

	inline void from_json(const nlohmann::json& _j, SCoRelation& _component)
	{
		_component.Values = _j.get<std::unordered_map<std::string, ERelation>>();
	}

	inline void to_json(nlohmann::json& _j, const SCoRelation& _component)
	{
		_j = _component.Values;
	}
}