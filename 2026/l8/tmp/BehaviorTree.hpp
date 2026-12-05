#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json.hpp>

#include "engine/ecs/EntityManager.hpp"
#include "engine/ai/Blackboard.hpp"

namespace engine::ecs::systems
{
	class CAiSystem;
}

namespace engine::ai
{
	enum class EBtStatus
	{
		Success,
		Failure,
		Running
	};

	struct SAiContext
	{
		engine::ecs::CEntityManager& Entities;
		engine::ecs::systems::CAiSystem& Ai;
		engine::ecs::entity_id_t Self;
		CBlackboard& Blackboard;
		float Dt = 0.f;
		float Time = 0.f;
	};

	///////////////////////////////////////////////////////////////////////////////////////
	// Override OnTick (required), OnEnter / OnExit (optional) and Load (JSON params)
	class IBtNode
	{
	public:

		virtual ~IBtNode() = default;
		virtual void Load(const nlohmann::json& _json) {}

		EBtStatus Tick(SAiContext& _ctx);
		void Abort(SAiContext& _ctx);
		[[nodiscard]] bool IsRunning() const { return m_Running; }

	public:

		std::string Name;

	protected:

		virtual void OnEnter(SAiContext& _ctx) {}
		[[nodiscard]] virtual EBtStatus OnTick(SAiContext& _ctx) = 0;
		virtual void OnExit(SAiContext& _ctx, bool _aborted) {}

	private:

		bool m_Running = false;
	};

	///////////////////////////////////////////////////////////////////////////////////////
	class CBtComposite : public IBtNode
	{
	public:

		std::vector<std::unique_ptr<IBtNode>> Children;

	protected:

		void OnExit(SAiContext& _ctx, bool _aborted) override;
	};

	///////////////////////////////////////////////////////////////////////////////////////
	class CBtDecorator : public IBtNode
	{
	public:

		std::unique_ptr<IBtNode> Child;

	protected:

		void OnExit(SAiContext& _ctx, bool _aborted) override;
		[[nodiscard]] EBtStatus TickChild(SAiContext& _ctx) { return Child ? Child->Tick(_ctx) : EBtStatus::Success; }
	};

	///////////////////////////////////////////////////////////////////////////////////////
	class CBtFactory
	{
	public:

		static constexpr std::string_view EXTENSION = ".bt";
		static bool IsBehaviorTreeFile(const std::filesystem::path& _path) { return _path.extension() == EXTENSION; }

		template<typename T>
		void Register(const std::string& _type)
		{
			static_assert(std::is_base_of_v<IBtNode, T>, "T must derive from IBtNode");
			m_Creators[_type] = [] { return std::make_unique<T>(); };
		}

		void RegisterBuiltInNodes();

		void LoadDirectory(const std::filesystem::path& _path);
		void LoadTree(const std::filesystem::path& _path);

		[[nodiscard]] bool HasTree(const std::string& _name) const { return m_Trees.contains(_name); }
		[[nodiscard]] size_t GetTreeCount() const { return m_Trees.size(); }
		[[nodiscard]] std::unique_ptr<IBtNode> Instantiate(const std::string& _name) const;
		[[nodiscard]] std::unique_ptr<IBtNode> CreateNode(const nlohmann::json& _json) const;

		[[nodiscard]] static std::filesystem::path GetDirectory();
		[[nodiscard]] static std::filesystem::path GetTreeFilePath(const std::string& _name);

	private:

		std::unordered_map<std::string, std::function<std::unique_ptr<IBtNode>()>> m_Creators;
		std::unordered_map<std::string, nlohmann::json> m_Trees;
	};
}