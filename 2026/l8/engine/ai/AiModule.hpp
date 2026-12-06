#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "engine/ai/BehaviorTree.hpp"

namespace engine::ai
{
	class IAiModule
	{
	public:

		virtual ~IAiModule() = default;

		virtual void Load(const nlohmann::json& _json) {}
		virtual void Initialize(SAiContext& _ctx) {}
		virtual void Frame(SAiContext& _ctx) {}

		[[nodiscard]] virtual const IAiModule* GetAnimationModule() const { return nullptr; }
	};
	///////////////////////////////////////////////////////////////////////////////////////
	class CAiModules
	{
	public:

		void Add(std::unique_ptr<IAiModule> _module) { m_Modules.push_back(std::move(_module)); }

		void Initialize(SAiContext& _ctx);
		void Frame(SAiContext& _ctx);

		[[nodiscard]] const IAiModule* GetAnimationModule() const;

		template<typename T>
		[[nodiscard]] T* Find() const
		{
			static_assert(std::is_base_of_v<IAiModule, T>, "T must derive from IAiModule");
			for (const std::unique_ptr<IAiModule>& module : m_Modules)
			{
				if (T* typed = dynamic_cast<T*>(module.get()))
				{
					return typed;
				}
			}
			return nullptr;
		}

	private:

		std::vector<std::unique_ptr<IAiModule>> m_Modules;
	};

	///////////////////////////////////////////////////////////////////////////////////////
	class CAiModuleFactory
	{
	public:

		void RegisterBuiltInModules();

		template<typename T>
		void Register()
		{
			static_assert(std::is_base_of_v<IAiModule, T>, "T must derive from IAiModule");
			m_Creators[std::string(T::NAME)] = [] { return std::make_unique<T>(); };
		}

		[[nodiscard]] std::shared_ptr<CAiModules> Create(const nlohmann::json& _modules) const;

	private:

		std::unordered_map<std::string, std::function<std::unique_ptr<IAiModule>()>> m_Creators;
	};
}