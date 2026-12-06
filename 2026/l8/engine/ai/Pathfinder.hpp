#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>
#include <SFML/System/Vector2.hpp>

#include "NavAreaCosts.hpp"

namespace engine::level
{
	class CLevelManager;
}

namespace engine::ai
{
	///////////////////////////////////////////////////////////////////////////////////////
	struct SNavigationConfig
	{
		static constexpr std::string_view FILE_NAME = "navigation.json";

		SNavAreaCosts AreaCosts; // Missing area = cost 1
	};
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SNavigationConfig, AreaCosts)

		///////////////////////////////////////////////////////////////////////////////////////
	struct SNavAgent
	{
		std::string_view Layer;
		const SNavAreaCosts* CostOverrides = nullptr;
	};

	struct SPathQuery
	{
		sf::Vector2i Start;
		sf::Vector2i Goal;
		SNavAgent Agent;
		int MaxExpandedNodes = 4096;
		bool AllowDiagonal = true;
	};

	struct SPathResult
	{
		std::vector<sf::Vector2i> Tiles;
		bool Complete = false;
	};

	struct STileHash
	{
		size_t operator()(sf::Vector2i _tile) const noexcept
		{
			const uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(_tile.x)) << 32) | static_cast<uint32_t>(_tile.y);
			return std::hash<uint64_t>{}(key);
		}
	};

	///////////////////////////////////////////////////////////////////////////////////////
	class CPathfinder
	{
	public:

		static constexpr float BLOCKED = -1.f;

		void SetConfig(SNavigationConfig _config);

		[[nodiscard]] float GetTileCost(const engine::level::CLevelManager& _level, sf::Vector2i _tile, const SNavAgent& _agent) const;
		[[nodiscard]] std::optional<SPathResult> FindPath(const engine::level::CLevelManager& _level, const SPathQuery& _query) const;
		[[nodiscard]] float GetAreaCost(engine::level::ENavArea _area) const { return m_Config.AreaCosts.Find(_area).value_or(1.f); }

	private:

		[[nodiscard]] float Heuristic(sf::Vector2i _a, sf::Vector2i _b) const;

	private:

		static constexpr float SQRT2 = 1.41421356f;

		struct SOpenNode
		{
			float F = 0.f;
			sf::Vector2i Tile;

			bool operator>(const SOpenNode& _other) const { return F > _other.F; }
		};

		static constexpr std::array<sf::Vector2i, 8> DIRECTIONS{ {
			{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 },
			{ 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } }
		};

		static constexpr float MIN_COST = 0.05f;

		SNavigationConfig m_Config;
		float m_MinCost = 1.f;
	};
}