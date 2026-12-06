#pragma once

#include <memory>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include "engine/ai/Blackboard.hpp"
#include "engine/ai/BehaviorTree.hpp"
#include "engine/ai/AiModule.hpp"

namespace engine::ecs::components
{
	struct SCoAiAgent
	{
		static constexpr std::string_view JSON_NAME = "AiAgent";
		///////////////////////////////////////////////////////////////////////////////////////
		std::string BehaviorTree;
		nlohmann::json BlackboardConfig = nlohmann::json::object();
		nlohmann::json ModuleConfig = nlohmann::json::object();

		///////////////////////////////////////////////////////////////////////////////////////
		// Runtime
		std::shared_ptr<engine::ai::IBtNode> Root;
		std::shared_ptr<engine::ai::CAiModules> Modules;
		engine::ai::CBlackboard Blackboard;
		bool Initialized = false;
	};

	inline void to_json(nlohmann::json& _json, const SCoAiAgent& _agent)
	{
		_json = nlohmann::json::object();
		_json["BehaviorTree"] = _agent.BehaviorTree;
		_json["Blackboard"] = _agent.BlackboardConfig;
		_json["Modules"] = _agent.ModuleConfig;
	}

	inline void from_json(const nlohmann::json& _json, SCoAiAgent& _agent)
	{
		_agent.BehaviorTree = _json.value("BehaviorTree", "");
		_agent.BlackboardConfig = _json.value("Blackboard", nlohmann::json::object());
		_agent.ModuleConfig = _json.value("Modules", nlohmann::json::object());
	}
}