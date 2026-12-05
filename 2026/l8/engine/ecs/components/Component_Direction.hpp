#pragma once

#include <nlohmann/json.hpp>

namespace engine::ecs::components
{
///////////////////////////////////////////////////////////////////////////////////////
	enum class EDirection
	{
		Up,
		Right,
		Down,
		Left
	};

	NLOHMANN_JSON_SERIALIZE_ENUM(EDirection, 
	{
		{ EDirection::Up, "Up" },
		{ EDirection::Right, "Right" },
		{ EDirection::Down, "Down" },
		{ EDirection::Left, "Left" },
	})

	[[nodiscard]] inline sf::Vector2f ToVector(EDirection _direction)
	{
		switch (_direction)
		{
			case EDirection::Up: return { 0.f, -1.f };
			case EDirection::Right: return { 1.f, 0.f };
			case EDirection::Down: return { 0.f, 1.f };
			case EDirection::Left: return { -1.f, 0.f };
		}

		return { 0.f, 1.f };
	}

	// Dominant axis wins
	[[nodiscard]] inline EDirection FromVector(sf::Vector2f _vector)
	{
		if (std::abs(_vector.x) >= std::abs(_vector.y))
		{
			return _vector.x >= 0.f ? EDirection::Right : EDirection::Left;
		}

		return _vector.y >= 0.f ? EDirection::Down : EDirection::Up;
	}

	struct SCoDirection
	{
		static constexpr std::string_view JSON_NAME = "Direction";
		///////////////////////////////////////////////////////////////////////////////////////
		EDirection Direction{ EDirection::Down };
	};
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SCoDirection, Direction)

}