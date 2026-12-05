#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <variant>

#include <nlohmann/json.hpp>
#include <SFML/System/Vector2.hpp>

#include "engine/ecs/EcsTypes.hpp"

namespace engine::ai
{
	inline constexpr const char* TARGET = "Target";										// engine::ecs::entity_id_t
	inline constexpr const char* TARGET_LOCATION = "TargetLocation";  // sf::Vector2f
	inline constexpr const char* INTERACTOR = "Interactor";           // SBbEntity
	inline constexpr const char* HOME_LOCATION = "HomeLocation";      // sf::Vector2f

	using bb_value_t = std::variant<bool, int, float, std::string, sf::Vector2f, engine::ecs::entity_id_t>;

	///////////////////////////////////////////////////////////////////////////////////////
	class CBlackboard
	{
	public:

		void Set(const std::string& _key, bb_value_t _value) { m_Values[_key] = std::move(_value); }
		void Clear(const std::string& _key) { m_Values.erase(_key); }
		[[nodiscard]] bool Has(const std::string& _key) const { return m_Values.contains(_key); }

		[[nodiscard]] const bb_value_t* Find(const std::string& _key) const
		{
			const auto it = m_Values.find(_key);
			return it != m_Values.end() ? &it->second : nullptr;
		}

		template<typename T>
		[[nodiscard]] std::optional<T> Get(const std::string& _key) const
		{
			const bb_value_t* value = Find(_key);
			const T* typed = value ? std::get_if<T>(value) : nullptr;
			return typed ? std::optional<T>(*typed) : std::nullopt;
		}

		void LoadDefaults(const nlohmann::json& _json);
		[[nodiscard]] static std::optional<bb_value_t> ValueFromJson(const nlohmann::json& _json);

	private:

		std::unordered_map<std::string, bb_value_t> m_Values;
	};
}