#include "AiSystem.hpp"

#include <algorithm>
#include <cmath>

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/VertexArray.hpp>

#include "engine/core/Logger.hpp"
#include "engine/filesystem/JsonSerialization.hpp"
#include "engine/filesystem/Paths.hpp"
#include "engine/game/Game.hpp"
#include "engine/ecs/systems/PhysicsSystem.hpp"
#include "engine/ecs/components/Component_Collider.hpp"
#include "engine/ecs/components/Component_RigidBody.hpp"
#include "engine/ecs/components/Component_Transform.hpp"
#include "engine/ecs/components/Component_Layer.hpp"
#include "engine/ai/Blackboard.hpp"

namespace engine::ecs::systems
{
	CAiSystem::CAiSystem()
	{
		m_BehaviorTrees.RegisterBuiltInNodes();
		m_BehaviorTrees.LoadDirectory(engine::ai::CBtFactory::GetDirectory());
		m_ModuleFactory.RegisterBuiltInModules();
		LoadNavigationConfig(GetNavigationConfigFilePath());
	}

	void CAiSystem::LoadNavigationConfig(const std::filesystem::path& _path)
	{
		std::optional<engine::ai::SNavigationConfig> config = engine::filesystem::Load<engine::ai::SNavigationConfig>(_path);
		if (!config)
		{
			LOG_ERROR("Failed to load navigation config: {}", _path.string());
			return;
		}

		m_Pathfinder.SetConfig(std::move(*config));
		LOG_INFO("Loaded navigation config '{}'", _path.string());
	}

	std::filesystem::path CAiSystem::GetNavigationConfigFilePath()
	{
		return engine::filesystem::Assets() / "ai" / engine::ai::SNavigationConfig::FILE_NAME;
	}

	void CAiSystem::Frame(engine::ecs::CEntityManager& _components, float _dt)
	{
		m_Time += _dt;

		CollectPerceivables(_components);
		UpdateSight(_components, _dt);
		UpdateBehavior(_components, _dt);
		UpdateMovement(_components, _dt);
		UpdateModules(_components, _dt);
	}

	//////////////////////////////// Utility ////////////////////////////////
	[[nodiscard]] engine::ecs::CEntityManager& CAiSystem::GetEntities() const
	{
		return engine::game::CGame::Get().GetEntityManager();
	}

	[[nodiscard]] sf::Vector2f CAiSystem::TileCenter(const engine::level::CLevelManager& _level, sf::Vector2i _tile) const
	{
		const sf::FloatRect rect = _level.TilesToWorld({ _tile, { 1, 1 } });
		return rect.position + rect.size * 0.5f;
	}

	[[nodiscard]] engine::ai::SNavAgent CAiSystem::MakeNavAgent(engine::ecs::entity_id_t _entity) const
	{
		const engine::ecs::components::SCoAiMovement* movement = GetEntities().FindComponent<engine::ecs::components::SCoAiMovement>(_entity);
		if (!movement)
		{
			ASSERT(false, "Entity does not have SCoAiMovement component");
			return {};
		}

		const engine::ecs::components::SCoLayer* layer = GetEntities().FindComponent<engine::ecs::components::SCoLayer>(_entity);
		if (!layer)
		{
			ASSERT(false, "Entity does not have SCoLayer component");
			return {};
		}

		return { layer->Name, &movement->AreaCosts };
	}

	//////////////////////////////// Perception ////////////////////////////////

	void CAiSystem::CollectPerceivables(engine::ecs::CEntityManager& _entities)
	{
		m_Perceivables.clear();
		_entities.ForEach<engine::ecs::components::SCoTags, engine::ecs::components::SCoTransform>([this](engine::ecs::entity_id_t _id, engine::ecs::components::SCoTags& _tags, engine::ecs::components::SCoTransform&)
			{
				m_Perceivables.push_back({ _id, GetEntityCenter(_id), &_tags });
			});
	}

	void CAiSystem::UpdateSight(engine::ecs::CEntityManager& _entities, float _dt)
	{
		_entities.ForEach<engine::ecs::components::SCoPerception, engine::ecs::components::SCoAiAgent, engine::ecs::components::SCoRelation>([&](engine::ecs::entity_id_t _id, engine::ecs::components::SCoPerception& _perception, engine::ecs::components::SCoAiAgent& _agent, engine::ecs::components::SCoRelation& _relation)
			{
				_perception.TimeSinceTargetSeen += _dt;
				_perception.UpdateTimer -= _dt;
				if (_perception.UpdateTimer > 0.f)
				{
					return;
				}
				_perception.UpdateTimer = _perception.UpdateInterval;

				const sf::Vector2f eye = GetEntityCenter(_id);
				const engine::ecs::components::SCoDirection* direction = _entities.FindComponent<engine::ecs::components::SCoDirection>(_id);
				const std::optional<engine::ecs::components::EDirection> facing = direction ? std::optional<engine::ecs::components::EDirection>(direction->Direction) : std::nullopt;

				const SPerceivable* best = nullptr;
				float best_distance = _perception.SightRadius;

				for (const SPerceivable& other : m_Perceivables)
				{
					if (other.Id == _id || _relation.GetRelation(other.Tags) != engine::ecs::components::ERelation::Hostile)
					{
						continue;
					}

					const float distance = (other.Position - eye).length();
					if (distance > best_distance || !CanSee(_perception, facing, eye, other.Position))
					{
						continue;
					}

					best = &other;
					best_distance = distance;
				}

				if (best)
				{
					_agent.Blackboard.Set(engine::ai::TARGET, best->Id);
					_agent.Blackboard.Set(engine::ai::TARGET_LOCATION, best->Position);
					_perception.TimeSinceTargetSeen = 0.f;
				}
				else if (_perception.TimeSinceTargetSeen > _perception.ForgetTime)
				{
					_agent.Blackboard.Clear(engine::ai::TARGET); // TargetLocation stays as "last known position"
				}
			});
	}

	bool CAiSystem::CanSee(const engine::ecs::components::SCoPerception& _perception, std::optional<engine::ecs::components::EDirection> _facing, sf::Vector2f _from, sf::Vector2f _to) const
	{
		const sf::Vector2f delta = _to - _from;
		const float distance = delta.length();
		if (distance <= 0.001f)
		{
			return true;
		}

		if (_facing && _perception.SightAngle < 360.f)
		{
			const float half_angle_cos = std::cos(sf::degrees(_perception.SightAngle * 0.5f).asRadians());
			if (ToVector(*_facing).dot(delta / distance) < half_angle_cos)
			{
				return false;
			}
		}

		if (!_perception.RequireLineOfSight)
		{
			return true;
		}

		const auto* physics = engine::game::CGame::Get().GetSystemManager().FindSystem<engine::ecs::systems::CPhysicsSystem>(engine::ecs::ESystemType::Physics);
		if (!physics)
		{
			return true;
		}

		engine::physics::STraceParams params;
		params.Start = _from;
		params.End = _to;
		params.TraceEntities = false;
		return physics->LineTrace(params).Type == engine::physics::ETraceHitType::None;
	}

	std::optional<engine::ecs::entity_id_t> CAiSystem::FindNearest(engine::ecs::entity_id_t _self, std::string_view _tag, std::optional<engine::ecs::components::ERelation> _relation, float _radius) const
	{
		const sf::Vector2f origin = GetEntityCenter(_self);
		const engine::ecs::components::SCoRelation* self_relation = GetEntities().FindComponent<engine::ecs::components::SCoRelation>(_self);

		std::optional<engine::ecs::entity_id_t> best;
		float best_distance = _radius;

		for (const SPerceivable& other : m_Perceivables)
		{
			if (other.Id == _self || (!_tag.empty() && !other.Tags->Has(_tag)))
			{
				continue;
			}

			if (_relation)
			{
				const engine::ecs::components::ERelation relation = self_relation ? self_relation->GetRelation(other.Tags) : engine::ecs::components::ERelation::Neutral;
				if (relation != *_relation)
				{
					continue;
				}
			}

			const float distance = (other.Position - origin).length();
			if (distance <= best_distance)
			{
				best = other.Id;
				best_distance = distance;
			}
		}

		return best;
	}

	void CAiSystem::RequestInteraction(engine::ecs::entity_id_t _npc, engine::ecs::entity_id_t _instigator)
	{
		if (engine::ecs::components::SCoAiAgent* agent = GetEntities().FindComponent<engine::ecs::components::SCoAiAgent>(_npc))
		{
			agent->Blackboard.Set(engine::ai::INTERACTOR, _instigator);
		}
	}

	//////////////////////////////// Behavior ////////////////////////////////

	void CAiSystem::UpdateBehavior(engine::ecs::CEntityManager& _entities, float _dt)
	{
		_entities.ForEach<engine::ecs::components::SCoAiAgent>([&](engine::ecs::entity_id_t _id, engine::ecs::components::SCoAiAgent& _agent)
			{
				if (!_agent.Initialized)
				{
					InitializeAgent(_id, _agent);
				}

				if (!_agent.Root)
				{
					return;
				}

				engine::ai::SAiContext context{ _entities, *this, _id, _agent.Blackboard, _dt, m_Time };
				(void)_agent.Root->Tick(context);
			});
	}

	void CAiSystem::InitializeAgent(engine::ecs::entity_id_t _entity, engine::ecs::components::SCoAiAgent& _agent)
	{
		_agent.Initialized = true;
		_agent.Blackboard.LoadDefaults(_agent.BlackboardConfig);
		_agent.Blackboard.Set(engine::ai::HOME_LOCATION, GetEntityCenter(_entity));

		_agent.Modules = m_ModuleFactory.Create(_agent.ModuleConfig);
		engine::ai::SAiContext context{ GetEntities(), *this, _entity, _agent.Blackboard, 0.f, m_Time };
		_agent.Modules->Initialize(context);

		_agent.Root = m_BehaviorTrees.Instantiate(_agent.BehaviorTree);
	}

	//////////////////////////////// Movement ////////////////////////////////
	engine::ai::EBtStatus CAiSystem::MoveTowards(engine::ecs::entity_id_t _entity, sf::Vector2f _goal, std::optional<float> _acceptance_radius)
	{
		engine::ecs::components::SCoAiMovement* movement = GetEntities().FindComponent<engine::ecs::components::SCoAiMovement>(_entity);
		if (!movement)
		{
			return engine::ai::EBtStatus::Failure;
		}

		const sf::Vector2f position = GetEntityCenter(_entity);
		if ((_goal - position).length() <= _acceptance_radius.value_or(movement->AcceptanceRadius))
		{
			StopMovement(_entity);
			return engine::ai::EBtStatus::Success;
		}

		const bool goal_moved = !movement->Goal || (*movement->Goal - _goal).length() > REPATH_GOAL_DISTANCE;
		const bool path_finished = movement->PathIndex >= movement->Path.size();
		if (goal_moved || path_finished || movement->RepathTimer <= 0.f)
		{
			movement->RepathTimer = movement->RepathInterval;
			if (!Repath(_entity, position, _goal))
			{
				StopMovement(_entity);
				return engine::ai::EBtStatus::Failure;
			}
		}

		return engine::ai::EBtStatus::Running;
	}

	void CAiSystem::StopMovement(engine::ecs::entity_id_t _entity)
	{
		if (engine::ecs::components::SCoAiMovement* movement = GetEntities().FindComponent<engine::ecs::components::SCoAiMovement>(_entity))
		{
			movement->Path.clear();
			movement->PathIndex = 0;
			movement->Goal.reset();
		}
	}

	bool CAiSystem::Repath(engine::ecs::entity_id_t _entity, sf::Vector2f _from, sf::Vector2f _goal) const
	{
		const engine::level::CLevelManager& level = engine::game::CGame::Get().GetLevelManager();
		if (!level.HasLevel())
		{
			return false;
		}

		engine::ai::SPathQuery query;
		query.Start = level.WorldToTile(_from);
		query.Goal = level.WorldToTile(_goal);
		query.Agent = MakeNavAgent(_entity);

		const std::optional<engine::ai::SPathResult> result = m_Pathfinder.FindPath(level, query);
		if (!result)
		{
			return false;
		}

		engine::ecs::components::SCoAiMovement* _movement = GetEntities().FindComponent<engine::ecs::components::SCoAiMovement>(_entity);

		if(!_movement)
		{
			ASSERT(false, "Entity does not have SCoAiMovement component");
			return false;
		}

		_movement->Path.clear();
		for (size_t i = 1; i < result->Tiles.size(); ++i)
		{
			_movement->Path.push_back(TileCenter(level, result->Tiles[i]));
		}

		if (result->Complete)
		{
			if (_movement->Path.empty())
			{
				_movement->Path.push_back(_goal);
			}
			else
			{
				_movement->Path.back() = _goal;
			}
		}
		else if (_movement->Path.empty())
		{
			return false;
		}

		_movement->PathIndex = 0;
		_movement->Goal = _goal;
		return true;
	}

	void CAiSystem::UpdateMovement(engine::ecs::CEntityManager& _entities, float _dt)
	{
		_entities.ForEach<engine::ecs::components::SCoAiMovement, engine::ecs::components::SCoRigidBody>([&](entity_id_t _id, engine::ecs::components::SCoAiMovement& _movement, engine::ecs::components::SCoRigidBody& _rigid_body)
			{
				_movement.RepathTimer -= _dt;

				sf::Vector2f velocity{ 0.f, 0.f };
				if (_movement.PathIndex < _movement.Path.size())
				{
					const sf::Vector2f delta = _movement.Path[_movement.PathIndex] - GetEntityCenter(_id);
					const float distance = delta.length();

					if (distance <= WAYPOINT_TOLERANCE)
					{
						++_movement.PathIndex;
					}
					else
					{
						const float speed = std::min(_movement.Speed, distance / std::max(_dt, 0.0001f));
						velocity = delta / distance * speed;
					}
				}

				_rigid_body.Velocity = velocity;

				if (velocity != sf::Vector2f{ 0.f, 0.f })
				{
					if (engine::ecs::components::SCoDirection* direction = _entities.FindComponent<engine::ecs::components::SCoDirection>(_id))
					{
						direction->Direction = engine::ecs::components::FromVector(velocity);
					}
				}
			});
	}

	std::optional<sf::Vector2f> CAiSystem::FindRandomNavigablePoint(entity_id_t _entity, sf::Vector2f _origin, float _radius)
	{
		static constexpr int MAX_ATTEMPTS = 8;

		const engine::ecs::components::SCoAiMovement* movement = GetEntities().FindComponent<engine::ecs::components::SCoAiMovement>(_entity);
		if (!movement)
		{
			return std::nullopt;
		}

		const engine::level::CLevelManager& level = engine::game::CGame::Get().GetLevelManager();
		const engine::ai::SNavAgent agent = MakeNavAgent(_entity);

		for (int attempt = 0; attempt < MAX_ATTEMPTS; ++attempt)
		{
			const sf::Angle angle = sf::degrees(RandomFloat(0.f, 360.f));
			const sf::Vector2f point = _origin + sf::Vector2f(RandomFloat(0.f, _radius), angle);
			const sf::Vector2i tile = level.WorldToTile(point);

			if (m_Pathfinder.GetTileCost(level, tile, agent) >= 0.f)
			{
				return TileCenter(level, tile);
			}
		}

		return std::nullopt;
	}

	//////////////////////////////// Modules ////////////////////////////////
	void CAiSystem::UpdateModules(engine::ecs::CEntityManager& _entities, float _dt)
	{
		_entities.ForEach<engine::ecs::components::SCoAiAgent>([&](engine::ecs::entity_id_t _id, engine::ecs::components::SCoAiAgent& _agent)
			{
				if (!_agent.Modules)
				{
					return;
				}

				engine::ai::SAiContext context{ _entities, *this, _id, _agent.Blackboard, _dt, m_Time };
				_agent.Modules->Frame(context);
			});
	}

	//////////////////////////////// Helpers ////////////////////////////////

	std::optional<sf::Vector2f> CAiSystem::ResolveLocation(const engine::ai::CBlackboard& _blackboard, const std::string& _key) const
	{
		if (const std::optional<sf::Vector2f> location = _blackboard.Get<sf::Vector2f>(_key))
		{
			return location;
		}

		if (const std::optional<entity_id_t> entity = _blackboard.Get<entity_id_t>(_key); entity && GetEntities().IsValid(*entity))
		{
			return GetEntityCenter(*entity);
		}

		return std::nullopt;
	}

	sf::Vector2f CAiSystem::GetEntityCenter(entity_id_t _entity) const
	{
		engine::ecs::CEntityManager& entities = GetEntities();

		const engine::ecs::components::SCoTransform* transform = entities.FindComponent<engine::ecs::components::SCoTransform>(_entity);
		if (!transform)
		{
			return {};
		}

		sf::Vector2f center = transform->Position;
		if (const engine::ecs::components::SCoCollider* collider = entities.FindComponent<engine::ecs::components::SCoCollider>(_entity))
		{
			center += collider->Offset;
			if (const auto* aabb = std::get_if<engine::physics::SAabbShape>(&collider->Shape))
			{
				center += aabb->Scaled(transform->Scale).Size * 0.5f;
			}
		}

		return center;
	}

	float CAiSystem::RandomFloat(float _min, float _max)
	{
		if (_max <= _min)
		{
			return _min;
		}

		return std::uniform_real_distribution<float>(_min, _max)(m_Random);
	}

	void CAiSystem::RenderDebug(sf::RenderTarget& _target) const
	{
		if (!DebugDraw)
		{
			return;
		}

		engine::ecs::CEntityManager& entities = GetEntities();

		entities.ForEach<engine::ecs::components::SCoAiMovement>([&](entity_id_t _id, engine::ecs::components::SCoAiMovement& _movement)
			{
				if (_movement.PathIndex >= _movement.Path.size())
				{
					return;
				}

				sf::VertexArray line(sf::PrimitiveType::LineStrip);
				line.append({ GetEntityCenter(_id), sf::Color::Cyan });
				for (size_t i = _movement.PathIndex; i < _movement.Path.size(); ++i)
				{
					line.append({ _movement.Path[i], sf::Color::Cyan });
				}
				_target.draw(line);
			});

		entities.ForEach<engine::ecs::components::SCoPerception>([&](engine::ecs::entity_id_t _id, engine::ecs::components::SCoPerception& _perception)
			{
				sf::CircleShape sight(_perception.SightRadius);
				sight.setOrigin({ _perception.SightRadius, _perception.SightRadius });
				sight.setPosition(GetEntityCenter(_id));
				sight.setFillColor(sf::Color::Transparent);
				sight.setOutlineColor(sf::Color(255, 255, 0, 96));
				sight.setOutlineThickness(1.f);
				_target.draw(sight);
			});
	}
}