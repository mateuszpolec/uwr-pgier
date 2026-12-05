#pragma once

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

namespace engine::ecs::components
{
	struct SCoTags
	{
		static constexpr std::string_view JSON_NAME = "Tags";
		///////////////////////////////////////////////////////////////////////////////////////
		std::vector<std::string> Values;

		[[nodiscard]] bool Has(std::string_view _tag) const
		{
			return std::find(Values.begin(), Values.end(), _tag) != Values.end();
		}
	};
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SCoTags, Values)
}