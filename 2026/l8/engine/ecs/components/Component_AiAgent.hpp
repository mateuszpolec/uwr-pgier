#pragma once

#include <memory>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include "engine/ai/Blackboard.hpp"
#include "engine/ai/BehaviorTree.hpp"

namespace engine::ecs::components
{
	struct SCoAiAgent
	{
		static constexpr std::string_view JSON_NAME = "AiAgent";
		///////////////////////////////////////////////////////////////////////////////////////
		std::string BehaviorTree;
		nlohmann::json Blackboard = nlohmann::json::object();

		///////////////////////////////////////////////////////////////////////////////////////
		// Runtime
		std::shared_ptr<engine::ai::IBtNode> Root;
		engine::ai::CBlackboard Memory;
		bool Initialized = false;
	};
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SCoAiAgent, BehaviorTree, Blackboard)
}