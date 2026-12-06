#include "AiModule.hpp"

#include "engine/core/Logger.hpp"
#include "engine/ai/AiMovementModule.hpp"

namespace engine::ai
{
	void CAiModules::Initialize(SAiContext& _ctx)
	{
		for (const std::unique_ptr<IAiModule>& module : m_Modules)
		{
			module->Initialize(_ctx);
		}
	}

	void CAiModules::Frame(SAiContext& _ctx)
	{
		for (const std::unique_ptr<IAiModule>& module : m_Modules)
		{
			module->Frame(_ctx);
		}
	}

	const IAiModule* CAiModules::GetAnimationModule() const
	{
		for (const std::unique_ptr<IAiModule>& module : m_Modules)
		{
			if (const IAiModule* animation_module = module->GetAnimationModule())
			{
				return animation_module;
			}
		}
		return nullptr;
	}

	///////////////////////////////////////////////////////////////////////////////////////
	void CAiModuleFactory::RegisterBuiltInModules()
	{
		Register<engine::ai::CAiMovementModule>();
	}

	std::shared_ptr<CAiModules> CAiModuleFactory::Create(const nlohmann::json& _modules) const
	{
		auto result = std::make_shared<CAiModules>();
		for (const auto& [name, config] : _modules.items())
		{
			const auto it = m_Creators.find(name);
			if (it == m_Creators.end())
			{
				LOG_ERROR("Unknown AI module '{}'", name);
				continue;
			}

			std::unique_ptr<IAiModule> module = it->second();
			module->Load(config);
			result->Add(std::move(module));
		}

		return result;
	}
}