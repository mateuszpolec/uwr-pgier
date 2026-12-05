#pragma once

#include <string_view>

#include <nlohmann/json.hpp>

namespace engine::ecs::components
{
	struct SCoPerception
	{
		static constexpr std::string_view JSON_NAME = "Perception";
		///////////////////////////////////////////////////////////////////////////////////////
		float SightRadius = 256.f;
		float SightAngle = 140.f;
		float ForgetTime = 3.f;
		float UpdateInterval = 0.2f;
		bool RequireLineOfSight = true;

		float UpdateTimer = 0.f;
		float TimeSinceTargetSeen = 0.f;
	};
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SCoPerception, SightRadius, SightAngle, ForgetTime, UpdateInterval, RequireLineOfSight)
}