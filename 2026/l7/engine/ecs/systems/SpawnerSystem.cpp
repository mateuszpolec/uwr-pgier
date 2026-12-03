#include <unordered_map>
#include <vector>

#include "SpawnerSystem.hpp"
#include "engine/core/Logger.hpp"
#include "engine/ecs/Entity.hpp"
#include "engine/ecs/components/Component_SpawnedBy.hpp"
#include "engine/ecs/components/Component_Spawner.hpp"
#include "engine/ecs/components/Component_Transform.hpp"
#include "engine/game/Game.hpp"

namespace engine::ecs::systems
{
	void CSpawnerSystem::Frame(CEntityManager& _components, float _dt)
	{
		if (!engine::game::CGame::Get().GetLevelManager().HasLevel())
		{
			return;
		}

		SpawnPending(_components);
		DespawnOutOfRange(_components);
	}

	void CSpawnerSystem::SpawnPending(CEntityManager& _components)
	{
		using namespace engine::ecs::components;
		engine::ecs::CPrefabManager& prefab_manager = engine::game::CGame::Get().GetPrefabManager();

		std::vector<entity_id_t> pending;
		_components.ForEach<SCoSpawner>([&pending](entity_id_t _id, const SCoSpawner& _spawner)
			{
				if (!_spawner.SpawnLimitReached)
				{
					pending.push_back(_id);
				}
			});

		if (pending.empty())
		{
			return;
		}

		std::unordered_map<sf::Vector2f, uint32_t, SSpawnerKeyHash> alive_count;
		_components.ForEach<SCoSpawnedBy>([&alive_count](entity_id_t, const SCoSpawnedBy& _spawned_by)
			{
				++alive_count[_spawned_by.Spawner];
			});

		for (const entity_id_t spawner_id : pending)
		{
			SCoSpawner& spawner_ref = _components.GetComponent<SCoSpawner>(spawner_id);
			spawner_ref.SpawnLimitReached = true;
			const SCoSpawner spawner = spawner_ref;

			const auto* spawner_transform = _components.FindComponent<SCoTransform>(spawner_id);
			if (!spawner_transform)
			{
				LOG_WARN("Spawner entity #{} has no Transform", spawner_id);
				continue;
			}

			const sf::Vector2f key = spawner_transform->Position;

			if (!prefab_manager.HasPrefab(spawner.Prefab))
			{
				LOG_WARN("Spawner at ({}, {}) references unknown prefab {}", key.x, key.y, spawner.Prefab);
				continue;
			}

			for (uint32_t i = alive_count[key]; i < spawner.SpawnCount; ++i)
			{
				engine::ecs::CEntity entity = prefab_manager.Instantiate(_components, spawner.Prefab, spawner.Preset);
				if (!entity.IsValid())
				{
					continue;
				}

				auto* transform = entity.FindComponent<SCoTransform>();
				if (!transform)
				{
					transform = &entity.AddComponent<SCoTransform>();
				}
				transform->Position = key;

				entity.AddComponent<SCoSpawnedBy>(SCoSpawnedBy{ key });
			}
		}
	}

	void CSpawnerSystem::DespawnOutOfRange(CEntityManager& _components)
	{
		using namespace engine::ecs::components;
		const engine::level::CLevelManager& level_manager = engine::game::CGame::Get().GetLevelManager();

		std::vector<entity_id_t> to_destroy;
		_components.ForEach<SCoSpawnedBy, SCoTransform>([&](entity_id_t _id, const SCoSpawnedBy&, const SCoTransform& _transform)
			{
				if (!level_manager.IsChunkLoaded(level_manager.WorldToChunk(_transform.Position)) && !level_manager.IsChunkPendingLoad(level_manager.WorldToChunk(_transform.Position)))
				{
					to_destroy.push_back(_id);
				}
			});

		for (const entity_id_t id : to_destroy)
		{
			_components.DestroyEntity(id);
		}
	}
}