#include "Component_Collider.hpp"

#include "engine/core/Logger.hpp"

namespace engine::ecs::components
{
	void from_json(const nlohmann::json& _j, SCoCollider& _component)
	{
		_component.Offset = _j.value("Offset", _component.Offset);

		const auto shape = _j.find("Shape");
		if (shape == _j.end())
		{
			return;
		}

		const std::string type = shape->value("Type", std::string(engine::physics::SAabbShape::JSON_NAME));
		if (type == engine::physics::SAabbShape::JSON_NAME)
		{
			_component.Shape = shape->get<engine::physics::SAabbShape>();
		}
		else
		{
			LOG_WARN("Unknown collider shape type '{}'", type);
		}
	}
}