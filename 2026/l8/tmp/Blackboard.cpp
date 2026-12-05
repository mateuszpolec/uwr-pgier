#include "Blackboard.hpp"

#include "engine/core/Logger.hpp"
#include "engine/filesystem/JsonSerializationSfml.hpp"

namespace engine::ai
{
	void CBlackboard::LoadDefaults(const nlohmann::json& _json)
	{
		if (!_json.is_object())
		{
			return;
		}

		for (const auto& [key, value] : _json.items())
		{
			if (std::optional<bb_value_t> parsed = ValueFromJson(value))
			{
				Set(key, std::move(*parsed));
			}
		}
	}

	// bool / int / float / string / [x, y] / { "x": .., "y": .. }
	std::optional<bb_value_t> CBlackboard::ValueFromJson(const nlohmann::json& _json)
	{
		if (_json.is_boolean())
		{
			return bb_value_t{ _json.get<bool>() };
		}
		if (_json.is_number_integer())
		{
			return bb_value_t{ _json.get<int>() };
		}
		if (_json.is_number_float())
		{
			return bb_value_t{ _json.get<float>() };
		}
		if (_json.is_string())
		{
			return bb_value_t{ _json.get<std::string>() };
		}
		if (_json.is_array() && _json.size() == 2)
		{
			return bb_value_t{ sf::Vector2f{ _json[0].get<float>(), _json[1].get<float>() } };
		}
		if (_json.is_object())
		{
			return bb_value_t{ _json.get<sf::Vector2f>() };
		}

		LOG_WARN("AI: unsupported blackboard value '{}'", _json.dump());
		return std::nullopt;
	}
}