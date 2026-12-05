#include "Pathfinder.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <queue>
#include <unordered_map>

#include "engine/level/LevelManager.hpp"

namespace engine::ai
{
	namespace
	{
		constexpr float SQRT2 = 1.41421356f;

		struct SOpenNode
		{
			float F = 0.f;
			sf::Vector2i Tile;

			bool operator>(const SOpenNode& _other) const { return F > _other.F; }
		};

		constexpr std::array<sf::Vector2i, 8> DIRECTIONS{ {
			{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 },
			{ 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } } };
	}

	void CPathfinder::SetConfig(SNavigationConfig _config)
	{
		m_Config = std::move(_config);
		m_MinCost = 1.f;

		for (const auto& [area, cost] : m_Config.AreaCosts.Values)
		{
			if (cost >= 0.f)
			{
				m_MinCost = std::min(m_MinCost, std::max(cost, MIN_COST));
			}
		}
	}

	float CPathfinder::GetTileCost(const engine::level::CLevelManager& _level, sf::Vector2i _tile, const SNavAgent& _agent) const
	{
		if (!_level.IsChunkLoaded(_level.TileToChunk(_tile)))
		{
			return BLOCKED;
		}

		for (const std::string& layer : _agent.BlockingLayers)
		{
			if (_level.FindCollisionRect(layer, _tile))
			{
				return BLOCKED;
			}
		}

		const engine::level::SNavAreaRectData* rect = _agent.Layer.empty() ? nullptr : _level.FindNavAreaRect(_agent.Layer, _tile);
		const engine::level::ENavArea area = rect ? rect->Area : engine::level::ENavArea::Default;

		std::optional<float> cost = _agent.CostOverrides ? _agent.CostOverrides->Find(area) : std::nullopt;
		if (!cost)
		{
			cost = m_Config.AreaCosts.Find(area);
		}

		const float value = cost.value_or(1.f);
		return value < 0.f ? BLOCKED : std::max(value, MIN_COST);
	}

	std::optional<SPathResult> CPathfinder::FindPath(const engine::level::CLevelManager& _level, const SPathQuery& _query) const
	{
		// Level queries are not cheap -> evaluate each tile once per search (still live between searches)
		std::unordered_map<sf::Vector2i, float, STileHash> cost_cache;
		const auto tile_cost = [&](sf::Vector2i _tile)
			{
				if (const auto it = cost_cache.find(_tile); it != cost_cache.end())
				{
					return it->second;
				}
				return cost_cache[_tile] = GetTileCost(_level, _tile, _query.Agent);
			};

		std::priority_queue<SOpenNode, std::vector<SOpenNode>, std::greater<>> open;
		std::unordered_map<sf::Vector2i, float, STileHash> g_cost;
		std::unordered_map<sf::Vector2i, sf::Vector2i, STileHash> came_from;

		g_cost[_query.Start] = 0.f;
		open.push({ Heuristic(_query.Start, _query.Goal), _query.Start });

		sf::Vector2i best = _query.Start;
		float best_heuristic = Heuristic(_query.Start, _query.Goal);
		int expanded = 0;

		while (!open.empty() && expanded < _query.MaxExpandedNodes)
		{
			const SOpenNode current = open.top();
			open.pop();

			const float g = g_cost[current.Tile];
			const float h = Heuristic(current.Tile, _query.Goal);

			if (current.F > g + h + 0.001f)
			{
				continue; // Stale queue entry
			}

			++expanded;

			if (h < best_heuristic)
			{
				best_heuristic = h;
				best = current.Tile;
			}

			if (current.Tile == _query.Goal)
			{
				best = _query.Goal;
				break;
			}

			for (const sf::Vector2i direction : DIRECTIONS)
			{
				const bool diagonal = direction.x != 0 && direction.y != 0;
				if (diagonal && !_query.AllowDiagonal)
				{
					continue;
				}

				const sf::Vector2i next = current.Tile + direction;
				const float next_cost = tile_cost(next);
				if (next_cost < 0.f)
				{
					continue;
				}

				// No corner cutting
				if (diagonal && (tile_cost(current.Tile + sf::Vector2i{ direction.x, 0 }) < 0.f || tile_cost(current.Tile + sf::Vector2i{ 0, direction.y }) < 0.f))
				{
					continue;
				}

				const float new_g = g + next_cost * (diagonal ? SQRT2 : 1.f);
				if (const auto it = g_cost.find(next); it != g_cost.end() && it->second <= new_g)
				{
					continue;
				}

				g_cost[next] = new_g;
				came_from[next] = current.Tile;
				open.push({ new_g + Heuristic(next, _query.Goal), next });
			}
		}

		if (best == _query.Start && _query.Start != _query.Goal)
		{
			return std::nullopt;
		}

		SPathResult result;
		result.Complete = best == _query.Goal;

		for (sf::Vector2i tile = best; ; tile = came_from.at(tile))
		{
			result.Tiles.push_back(tile);
			if (tile == _query.Start)
			{
				break;
			}
		}

		std::reverse(result.Tiles.begin(), result.Tiles.end());
		return result;
	}

	float CPathfinder::Heuristic(sf::Vector2i _a, sf::Vector2i _b) const
	{
		const float dx = static_cast<float>(std::abs(_a.x - _b.x));
		const float dy = static_cast<float>(std::abs(_a.y - _b.y));
		return (dx + dy + (SQRT2 - 2.f) * std::min(dx, dy)) * m_MinCost;
	}
}