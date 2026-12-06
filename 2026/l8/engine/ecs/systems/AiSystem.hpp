#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <random>
#include <string>
#include <string_view>
#include <vector>

#include <SFML/Graphics/RenderTarget.hpp>

#include "engine/ecs/SystemManager.hpp"
#include "engine/ecs/components/Component_AiAgent.hpp"
#include "engine/ecs/components/Component_AiMovement.hpp"
#include "engine/ecs/components/Component_Direction.hpp"
#include "engine/ecs/components/Component_Perception.hpp"
#include "engine/ecs/components/Component_Relation.hpp"
#include "engine/ecs/components/Component_Tags.hpp"
#include "engine/ecs/EcsTypes.hpp"
#include "engine/ai/BehaviorTree.hpp"
#include "engine/ai/Pathfinder.hpp"

namespace engine::ecs::systems
{
	class CAiSystem : public engine::ecs::ISystem
	{
	public:

		CAiSystem();

		void LoadNavigationConfig(const std::filesystem::path& _path);

		void Frame(engine::ecs::CEntityManager& _components, float _dt) override;
		void RenderDebug(sf::RenderTarget& _target) const;
		engine::ecs::ESystemType GetType() const override { return engine::ecs::ESystemType::Ai; }

		void RequestInteraction(engine::ecs::entity_id_t _npc, engine::ecs::entity_id_t _instigator);
		[[nodiscard]] std::optional<engine::ecs::entity_id_t> FindNearest(engine::ecs::entity_id_t _self, std::string_view _tag, std::optional<engine::ecs::components::ERelation> _relation, float _radius) const;

		[[nodiscard]] engine::ai::EBtStatus MoveTowards(engine::ecs::entity_id_t _entity, sf::Vector2f _goal, std::optional<float> _acceptance_radius);
		void StopMovement(engine::ecs::entity_id_t _entity);
		[[nodiscard]] std::optional<sf::Vector2f> FindRandomNavigablePoint(engine::ecs::entity_id_t _entity, sf::Vector2f _origin, float _radius);

		[[nodiscard]] std::optional<sf::Vector2f> ResolveLocation(const engine::ai::CBlackboard& _blackboard, const std::string& _key) const;
		[[nodiscard]] sf::Vector2f GetEntityCenter(engine::ecs::entity_id_t _entity) const;
		[[nodiscard]] float RandomFloat(float _min, float _max);

		[[nodiscard]] engine::ai::CBtFactory& GetBehaviorTrees() { return m_BehaviorTrees; }
		[[nodiscard]] const engine::ai::CPathfinder& GetPathfinder() const { return m_Pathfinder; }

		[[nodiscard]] static std::filesystem::path GetNavigationConfigFilePath();

	public:

		bool DebugDraw = false;

	private:

		engine::ecs::CEntityManager& GetEntities() const;
		[[nodiscard]] sf::Vector2f TileCenter(const engine::level::CLevelManager& _level, sf::Vector2i _tile) const;
		engine::ai::SNavAgent MakeNavAgent(engine::ecs::entity_id_t _entity) const;

		struct SPerceivable
		{
			engine::ecs::entity_id_t Id;
			sf::Vector2f Position;
			const engine::ecs::components::SCoTags* Tags; // Valid for the current frame only
		};

		void CollectPerceivables(engine::ecs::CEntityManager& _entities);
		void UpdateSight(engine::ecs::CEntityManager& _entities, float _dt);
		void UpdateBehavior(engine::ecs::CEntityManager& _entities, float _dt);
		void UpdateMovement(engine::ecs::CEntityManager& _entities, float _dt);
		void UpdateModules(engine::ecs::CEntityManager& _entities, float _dt);

		void InitializeAgent(entity_id_t _entity, engine::ecs::components::SCoAiAgent& _agent);
		[[nodiscard]] bool CanSee(const engine::ecs::components::SCoPerception& _perception, std::optional<engine::ecs::components::EDirection> _facing, sf::Vector2f _from, sf::Vector2f _to) const;
		[[nodiscard]] bool Repath(engine::ecs::entity_id_t _entity, sf::Vector2f _from, sf::Vector2f _goal) const;

	private:

		static constexpr float REPATH_GOAL_DISTANCE = 16.f; // [px]
		static constexpr float WAYPOINT_TOLERANCE = 4.f;    // [px]

		engine::ai::CBtFactory m_BehaviorTrees;
		engine::ai::CAiModuleFactory m_ModuleFactory;
		engine::ai::CPathfinder m_Pathfinder;

		std::vector<SPerceivable> m_Perceivables;
		std::mt19937 m_Random{ std::random_device{}() };
		float m_Time = 0.f;
	};
}