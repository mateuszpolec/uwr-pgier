#include "BehaviorTreeNodes.hpp"

#include "engine/ecs/systems/AiSystem.hpp"
#include "engine/ecs/EcsTypes.hpp"

namespace engine::ai
{
	void CBtFactory::RegisterBuiltInNodes()
	{
		Register<nodes::CSequence>("Sequence");
		Register<nodes::CSelector>("Selector");

		Register<nodes::CInverter>("Inverter");
		Register<nodes::CForceSuccess>("ForceSuccess");
		Register<nodes::CLoop>("Loop");
		Register<nodes::CCooldown>("Cooldown");
		Register<nodes::CCheckBlackboard>("CheckBlackboard");
		Register<nodes::CSubTree>("SubTree");

		Register<nodes::CWait>("Wait");
		Register<nodes::CSetBlackboard>("SetBlackboard");
		Register<nodes::CClearBlackboard>("ClearBlackboard");
		Register<nodes::CMoveTo>("MoveTo");
		Register<nodes::CWander>("Wander");
		Register<nodes::CPatrol>("Patrol");
		Register<nodes::CStopMovement>("StopMovement");
		Register<nodes::CFindNearest>("FindNearest");
	}
}

namespace engine::ai::nodes
{
	//////////////////////////////// Composites ////////////////////////////////
	//////////////////////////////////////////////////////////
	EBtStatus CSequence::OnTick(SAiContext& _ctx)
	{
		while (m_Index < Children.size())
		{
			const EBtStatus status = Children[m_Index]->Tick(_ctx);
			if (status != EBtStatus::Success)
			{
				return status;
			}
			++m_Index;
		}

		return EBtStatus::Success;
	}

	EBtStatus CSelector::OnTick(SAiContext& _ctx)
	{
		for (size_t i = 0; i < Children.size(); ++i)
		{
			const EBtStatus status = Children[i]->Tick(_ctx);
			if (status == EBtStatus::Failure)
			{
				continue;
			}

			for (size_t j = i + 1; j < Children.size(); ++j)
			{
				Children[j]->Abort(_ctx);
			}

			return status;
		}

		return EBtStatus::Failure;
	}

	//////////////////////////////// Decorators ////////////////////////////////
	//////////////////////////////////////////////////////////
	EBtStatus CInverter::OnTick(SAiContext& _ctx)
	{
		const EBtStatus status = TickChild(_ctx);
		if (status == EBtStatus::Running)
		{
			return status;
		}

		return status == EBtStatus::Success ? EBtStatus::Failure : EBtStatus::Success;
	}

	//////////////////////////////////////////////////////////
	EBtStatus CForceSuccess::OnTick(SAiContext& _ctx)
	{
		return TickChild(_ctx) == EBtStatus::Running ? EBtStatus::Running : EBtStatus::Success;
	}

	//////////////////////////////////////////////////////////
	EBtStatus CLoop::OnTick(SAiContext& _ctx)
	{
		const EBtStatus status = TickChild(_ctx);
		if (status != EBtStatus::Success)
		{
			return status;
		}

		++m_Done;
		return m_Count > 0 && m_Done >= m_Count ? EBtStatus::Success : EBtStatus::Running;
	}

	//////////////////////////////////////////////////////////
	EBtStatus CCooldown::OnTick(SAiContext& _ctx)
	{
		const bool child_running = Child && Child->IsRunning();
		if (!child_running && _ctx.Time < m_ReadyAt)
		{
			return EBtStatus::Failure;
		}

		const EBtStatus status = TickChild(_ctx);
		if (status != EBtStatus::Running)
		{
			m_ReadyAt = _ctx.Time + m_Duration;
		}

		return status;
	}

	//////////////////////////////////////////////////////////
	void CCheckBlackboard::Load(const nlohmann::json& _json)
	{
		m_Key = _json.value("Key", "");

		const std::string op = _json.value("Op", "IsSet");
		m_Op = op == "IsNotSet" ? EOp::IsNotSet
			: op == "Equals" ? EOp::Equals
			: op == "NotEquals" ? EOp::NotEquals
			: EOp::IsSet;

		if (_json.contains("Value"))
		{
			m_Value = CBlackboard::ValueFromJson(_json["Value"]);
		}
	}

	bool CCheckBlackboard::Evaluate(const CBlackboard& _blackboard) const
	{
		const bb_value_t* value = _blackboard.Find(m_Key);
		const bool equals = value && m_Value && *value == *m_Value;

		switch (m_Op)
		{
			case EOp::IsSet: return value != nullptr;
			case EOp::IsNotSet: return value == nullptr;
			case EOp::Equals: return equals;
			case EOp::NotEquals: return !equals;
		}

		return false;
	}

	EBtStatus CCheckBlackboard::OnTick(SAiContext& _ctx)
	{
		return Evaluate(_ctx.Blackboard) ? TickChild(_ctx) : EBtStatus::Failure;
	}

	//////////////////////////////////////////////////////////
	void CSubTree::OnEnter(SAiContext& _ctx)
	{
		if (!Child)
		{
			Child = _ctx.Ai.GetBehaviorTrees().Instantiate(m_Tree);
		}
	}

	EBtStatus CSubTree::OnTick(SAiContext& _ctx)
	{
		return Child ? Child->Tick(_ctx) : EBtStatus::Failure;
	}

	//////////////////////////////// Tasks ////////////////////////////////
	//////////////////////////////////////////////////////////
	void CWait::Load(const nlohmann::json& _json)
	{
		m_Duration = _json.value("Duration", 1.f);
		m_Deviation = _json.value("Deviation", 0.f);
	}

	void CWait::OnEnter(SAiContext& _ctx)
	{
		m_Remaining = m_Duration + _ctx.Ai.RandomFloat(-m_Deviation, m_Deviation);
	}

	EBtStatus CWait::OnTick(SAiContext& _ctx)
	{
		m_Remaining -= _ctx.Dt;
		return m_Remaining <= 0.f ? EBtStatus::Success : EBtStatus::Running;
	}

	//////////////////////////////////////////////////////////
	void CSetBlackboard::Load(const nlohmann::json& _json)
	{
		m_Key = _json.value("Key", "");
		if (_json.contains("Value"))
		{
			m_Value = CBlackboard::ValueFromJson(_json["Value"]);
		}
	}

	EBtStatus CSetBlackboard::OnTick(SAiContext& _ctx)
	{
		if (!m_Value)
		{
			return EBtStatus::Failure;
		}

		_ctx.Blackboard.Set(m_Key, *m_Value);
		return EBtStatus::Success;
	}

	//////////////////////////////////////////////////////////
	EBtStatus CClearBlackboard::OnTick(SAiContext& _ctx)
	{
		_ctx.Blackboard.Clear(m_Key);
		return EBtStatus::Success;
	}

	//////////////////////////////////////////////////////////
	void CMoveTo::Load(const nlohmann::json& _json)
	{
		m_Key = _json.value("Key", std::string(TARGET));
		if (_json.contains("AcceptanceRadius"))
		{
			m_AcceptanceRadius = _json["AcceptanceRadius"].get<float>();
		}
	}

	EBtStatus CMoveTo::OnTick(SAiContext& _ctx)
	{
		const std::optional<sf::Vector2f> goal = _ctx.Ai.ResolveLocation(_ctx.Blackboard, m_Key);
		if (!goal)
		{
			return EBtStatus::Failure;
		}

		return _ctx.Ai.MoveTowards(_ctx.Self, *goal, m_AcceptanceRadius);
	}

	void CMoveTo::OnExit(SAiContext& _ctx, bool _aborted)
	{
		_ctx.Ai.StopMovement(_ctx.Self);
	}

	//////////////////////////////////////////////////////////
	void CWander::OnEnter(SAiContext& _ctx)
	{
		const sf::Vector2f home = _ctx.Blackboard.Get<sf::Vector2f>(HOME_LOCATION).value_or(_ctx.Ai.GetEntityCenter(_ctx.Self));
		m_Destination = _ctx.Ai.FindRandomNavigablePoint(_ctx.Self, home, m_Radius);
	}

	EBtStatus CWander::OnTick(SAiContext& _ctx)
	{
		return m_Destination ? _ctx.Ai.MoveTowards(_ctx.Self, *m_Destination, std::nullopt) : EBtStatus::Failure;
	}

	void CWander::OnExit(SAiContext& _ctx, bool _aborted)
	{
		_ctx.Ai.StopMovement(_ctx.Self);
	}

	//////////////////////////////////////////////////////////
	void CPatrol::Load(const nlohmann::json& _json)
	{
		for (const nlohmann::json& point : _json.value("Points", nlohmann::json::array()))
		{
			m_Points.emplace_back(point[0].get<float>(), point[1].get<float>());
		}
	}

	EBtStatus CPatrol::OnTick(SAiContext& _ctx)
	{
		if (m_Points.empty())
		{
			return EBtStatus::Failure;
		}

		const EBtStatus status = _ctx.Ai.MoveTowards(_ctx.Self, m_Points[m_Index], std::nullopt);
		if (status == EBtStatus::Success)
		{
			m_Index = (m_Index + 1) % m_Points.size();
		}

		return status;
	}

	void CPatrol::OnExit(SAiContext& _ctx, bool _aborted)
	{
		_ctx.Ai.StopMovement(_ctx.Self);
	}

	//////////////////////////////////////////////////////////
	EBtStatus CStopMovement::OnTick(SAiContext& _ctx)
	{
		_ctx.Ai.StopMovement(_ctx.Self);
		return EBtStatus::Success;
	}

	//////////////////////////////////////////////////////////
	void CFindNearest::Load(const nlohmann::json& _json)
	{
		m_Tag = _json.value("Tag", "");
		m_Radius = _json.value("Radius", 512.f);
		m_Key = _json.value("Key", std::string(TARGET));
		if (_json.contains("Relation"))
		{
			m_Relation = _json["Relation"].get<engine::ecs::components::ERelation>();
		}
	}

	EBtStatus CFindNearest::OnTick(SAiContext& _ctx)
	{
		const std::optional<engine::ecs::entity_id_t> found = _ctx.Ai.FindNearest(_ctx.Self, m_Tag, m_Relation, m_Radius);
		if (!found)
		{
			_ctx.Blackboard.Clear(m_Key);
			return EBtStatus::Failure;
		}

		_ctx.Blackboard.Set(m_Key, engine::ecs::entity_id_t{ *found });
		return EBtStatus::Success;
	}
}