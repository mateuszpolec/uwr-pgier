#include "Component_Layer.hpp"

#include "engine/game/Game.hpp"
#include "engine/level/LevelManager.hpp"

#include "engine/core/Assert.hpp"

namespace engine::ecs::components
{
	void from_json(const nlohmann::json& _j, SCoLayer& _component)
	{
		ASSERT(_j.contains("Name"), "Layer component must define a Name!");
		_component.Set(_j.value("Name", _component.Name));
	}

	void SCoLayer::Set(std::string _name)
	{
		Name = std::move(_name);
		Index = -1;
	}

	void SCoLayer::FindLayerIndex()
	{
		if (Name.empty())
		{
			ASSERT(false, "Layer component must define a Name!");
			return;
		}

		if (Index != -1)
		{
			return;
		}

		const engine::level::CLevelManager& level_manager = engine::game::CGame::Get().GetLevelManager();
		if (!level_manager.HasLevel())
		{
			return;
		}

		Index = level_manager.GetInfo().FindLayerIndex(Name);
		if (Index == -1)
		{
			ASSERT(false, "Layer component has an invalid Name: " + Name);
			Index = 0;
		}
	}
}