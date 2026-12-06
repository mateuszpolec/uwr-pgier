#pragma once

#include <optional>
#include <string>
#include <vector>

#include <SFML/System/Vector2.hpp>

#include "BehaviorTree.hpp"
#include "Blackboard.hpp"
#include "engine/ecs/components/Component_Relation.hpp"

namespace engine::ai::nodes
{
	//////////////////////////////// Composites ////////////////////////////////
	//////////////////////////////////////////////////////////
	class CSequence : public CBtComposite
	{
		protected:

			void OnEnter(SAiContext& _ctx) override { m_Index = 0; }
			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;

		private:

			size_t m_Index = 0;
	};

	//////////////////////////////////////////////////////////
	class CSelector : public CBtComposite
	{
		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;
	};

	//////////////////////////////// Decorators ////////////////////////////////
	//////////////////////////////////////////////////////////
	class CInverter : public CBtDecorator
	{
		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;
	};

	//////////////////////////////////////////////////////////
	class CForceSuccess : public CBtDecorator
	{
		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;
	};

	//////////////////////////////////////////////////////////
	class CLoop : public CBtDecorator
	{
		public:

			void Load(const nlohmann::json& _json) override { m_Count = _json.value("Count", -1); }

		protected:

			void OnEnter(SAiContext& _ctx) override { m_Done = 0; }
			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;

		private:
		
			int m_Count = -1; // -1 = infinite
			int m_Done = 0;
	};

	//////////////////////////////////////////////////////////
	class CCooldown : public CBtDecorator
	{
	public:

		void Load(const nlohmann::json& _json) override { m_Duration = _json.value("Duration", 1.f); }

		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;

		private:

			float m_Duration = 1.f;
			float m_ReadyAt = 0.f;
	};

	//////////////////////////////////////////////////////////
	class CCheckBlackboard : public CBtDecorator
	{
		public:

			void Load(const nlohmann::json& _json) override;

		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;

		private:

			enum class EOp { IsSet, IsNotSet, Equals, NotEquals };
			[[nodiscard]] bool Evaluate(const CBlackboard& _blackboard) const;

			std::string m_Key;
			EOp m_Op{ EOp::IsSet };
			std::optional<bb_value_t> m_Value;
	};

	//////////////////////////////////////////////////////////
	class CSubTree : public CBtDecorator
	{
		public:

			void Load(const nlohmann::json& _json) override { m_Tree = _json.value("Tree", ""); }

		protected:

			void OnEnter(SAiContext& _ctx) override;
			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;

		private:

			std::string m_Tree;
	};

	//////////////////////////////////////////////////////////
	class CCheckDistance : public CBtDecorator
	{
		public:

			void Load(const nlohmann::json& _json) override;

		protected:
			
			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;

		private:

			std::string m_Key = TARGET;
			float m_Distance = 128.f;
			bool m_LessThan = true;
	};

	//////////////////////////////// Tasks ////////////////////////////////
	//////////////////////////////////////////////////////////
	class CWait : public IBtNode
	{
		public:

			void Load(const nlohmann::json& _json) override;

	protected:

			void OnEnter(SAiContext& _ctx) override;
			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;

		private:

			float m_Duration = 1.f;
			float m_Deviation = 0.f;
			float m_Remaining = 0.f;
	};

	//////////////////////////////////////////////////////////
	class CSetBlackboard : public IBtNode
	{
		public:

			void Load(const nlohmann::json& _json) override;

		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;

		private:

			std::string m_Key;
			std::optional<bb_value_t> m_Value;
	};

	//////////////////////////////////////////////////////////
	class CClearBlackboard : public IBtNode
	{
		public:

			void Load(const nlohmann::json& _json) override { m_Key = _json.value("Key", ""); }

		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;
		
		private:

			std::string m_Key;
	};

	//////////////////////////////////////////////////////////
	class CMoveTo : public IBtNode
	{
		public:

			void Load(const nlohmann::json& _json) override;

		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;
			void OnExit(SAiContext& _ctx, bool _aborted) override;

		private:

			std::string m_Key = TARGET;
			std::optional<float> m_AcceptanceRadius;
	};

	//////////////////////////////////////////////////////////
	class CWander : public IBtNode
	{
		public:

			void Load(const nlohmann::json& _json) override { m_Radius = _json.value("Radius", 128.f); }

		protected:

			void OnEnter(SAiContext& _ctx) override;
			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;
			void OnExit(SAiContext& _ctx, bool _aborted) override;

		private:

			float m_Radius = 128.f;
			std::optional<sf::Vector2f> m_Destination;
	};

	//////////////////////////////////////////////////////////
	class CPatrol : public IBtNode
	{
		public:

			void Load(const nlohmann::json& _json) override;

		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;
			void OnExit(SAiContext& _ctx, bool _aborted) override;

		private:

			std::vector<sf::Vector2f> m_Points;
			size_t m_Index = 0;
	};

	//////////////////////////////////////////////////////////
	class CStopMovement : public IBtNode
	{
		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;
	};

	//////////////////////////////////////////////////////////
	class CFindNearest : public IBtNode
	{
		public:

			void Load(const nlohmann::json& _json) override;

		protected:

			[[nodiscard]] EBtStatus OnTick(SAiContext& _ctx) override;

		private:

			std::string m_Tag;
			std::optional<engine::ecs::components::ERelation> m_Relation;
			float m_Radius = 512.f;
			std::string m_Key = TARGET;
	};
}