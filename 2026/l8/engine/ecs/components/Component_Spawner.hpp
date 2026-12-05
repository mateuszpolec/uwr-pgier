#pragma once

#include <bit>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>
#include <SFML/System/Vector2.hpp>

namespace engine::ecs::components
{
	struct SCoSpawner
	{
		static constexpr std::string_view JSON_NAME = "Spawner";
		///////////////////////////////////////////////////////////////////////////////////////
		std::string Prefab;
		std::string Preset;
		uint32_t SpawnCount = 1;
		bool SpawnLimitReached = false;
	};
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SCoSpawner, Prefab, Preset, SpawnCount)

	///////////////////////////////////////////////////////////////////////////////////////
	struct SSpawnerKeyHash
	{
		size_t operator()(const sf::Vector2f _key) const noexcept
		{
			const uint64_t key = (static_cast<uint64_t>(std::bit_cast<uint32_t>(_key.x)) << 32) | std::bit_cast<uint32_t>(_key.y);
			return std::hash<uint64_t>{}(key);
		}
	};
}