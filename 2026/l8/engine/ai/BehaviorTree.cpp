#include "BehaviorTree.hpp"

#include "engine/ecs/systems/AiSystem.hpp"

#include "engine/core/Logger.hpp"
#include "engine/filesystem/JsonSerialization.hpp"
#include "engine/filesystem/Paths.hpp"
#include "engine/ai/BehaviorTreeNodes.hpp"

namespace engine::ai
{
	EBtStatus IBtNode::Tick(SAiContext& _ctx)
	{
		if (!m_Running)
		{
			m_Running = true;
			OnEnter(_ctx);
		}

		const EBtStatus status = OnTick(_ctx);
		if (status != EBtStatus::Running)
		{
			m_Running = false;
			OnExit(_ctx, false);
		}

		return status;
	}

	void IBtNode::Abort(SAiContext& _ctx)
	{
		if (!m_Running)
		{
			return;
		}

		m_Running = false;
		OnExit(_ctx, true);
	}

	void CBtComposite::OnExit(SAiContext& _ctx, bool _aborted)
	{
		for (const std::unique_ptr<IBtNode>& child : Children)
		{
			child->Abort(_ctx);
		}
	}

	void CBtDecorator::OnExit(SAiContext& _ctx, bool _aborted)
	{
		if (Child)
		{
			Child->Abort(_ctx);
		}
	}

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
		Register<nodes::CCheckDistance>("CheckDistance");

		Register<nodes::CWait>("Wait");
		Register<nodes::CSetBlackboard>("SetBlackboard");
		Register<nodes::CClearBlackboard>("ClearBlackboard");
		Register<nodes::CMoveTo>("MoveTo");
		Register<nodes::CWander>("Wander");
		Register<nodes::CPatrol>("Patrol");
		Register<nodes::CStopMovement>("StopMovement");
		Register<nodes::CFindNearest>("FindNearest");
	}

	void CBtFactory::LoadDirectory(const std::filesystem::path& _path)
	{
		if (!std::filesystem::exists(_path) || !std::filesystem::is_directory(_path))
		{
			LOG_ERROR("Behavior tree directory does not exist: {}", _path.string());
			return;
		}

		for (const auto& entry : std::filesystem::directory_iterator(_path))
		{
			if (!IsBehaviorTreeFile(entry))
			{
				continue;
			}

			LoadTree(entry.path());
		}
	}

	void CBtFactory::LoadTree(const std::filesystem::path& _path)
	{
		std::optional<nlohmann::json> tree = engine::filesystem::Load<nlohmann::json>(_path);
		if (!tree)
		{
			LOG_ERROR("Failed to load behavior tree: {}", _path.string());
			return;
		}

		const std::string name = _path.stem().string();
		m_Trees.insert_or_assign(name, std::move(*tree));
		LOG_INFO("Loaded behavior tree '{}'", name);
	}

	std::filesystem::path CBtFactory::GetDirectory()
	{
		return engine::filesystem::Assets() / "ai";
	}

	std::filesystem::path CBtFactory::GetTreeFilePath(const std::string& _name)
	{
		std::filesystem::path path = GetDirectory() / _name;
		path += EXTENSION;
		return path;
	}

	std::unique_ptr<IBtNode> CBtFactory::Instantiate(const std::string& _name) const
	{
		const auto it = m_Trees.find(_name);
		if (it == m_Trees.end())
		{
			LOG_WARN("AI: unknown behavior tree '{}'", _name);
			return nullptr;
		}

		return CreateNode(it->second);
	}

	std::unique_ptr<IBtNode> CBtFactory::CreateNode(const nlohmann::json& _json) const
	{
		const std::string type = _json.value("Type", "");
		const auto it = m_Creators.find(type);
		if (it == m_Creators.end())
		{
			LOG_WARN("AI: unknown behavior tree node type '{}'", type);
			return nullptr;
		}

		std::unique_ptr<IBtNode> node = it->second();
		node->Name = _json.value("Name", type);
		node->Load(_json);

		if (auto* composite = dynamic_cast<CBtComposite*>(node.get()))
		{
			for (const nlohmann::json& child_json : _json.value("Children", nlohmann::json::array()))
			{
				if (std::unique_ptr<IBtNode> child = CreateNode(child_json))
				{
					composite->Children.push_back(std::move(child));
				}
			}
		}
		else if (auto* decorator = dynamic_cast<CBtDecorator*>(node.get()); decorator && _json.contains("Child"))
		{
			decorator->Child = CreateNode(_json["Child"]);
		}

		return node;
	}
}