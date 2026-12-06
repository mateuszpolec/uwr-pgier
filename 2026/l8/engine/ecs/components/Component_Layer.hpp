#pragma once

#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

namespace engine::ecs::components
{
	struct SCoLayer
	{
		static constexpr std::string_view JSON_NAME = "Layer";
		///////////////////////////////////////////////////////////////////////////////////////
		std::string Name;
		int Index = -1; // Set by level.

		///////////////////////////////////////////////////////////////////////////////////////
		void FindLayerIndex();
		void Set(std::string _name);
	};

	void from_json(const nlohmann::json& _j, SCoLayer& _component);
}