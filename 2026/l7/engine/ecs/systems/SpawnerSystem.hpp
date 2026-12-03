#pragma once

#include "engine/ecs/SystemManager.hpp"

namespace engine::ecs::systems
{
	class CSpawnerSystem : public engine::ecs::ISystem
	{
	public:

		void Frame(CEntityManager& _components, float _dt) override;
		ESystemType GetType() const override { return ESystemType::Spawner; }

	private:

		static void SpawnPending(CEntityManager& _components);
		static void DespawnOutOfRange(CEntityManager& _components);
	};
}